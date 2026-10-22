#include "DvdReader.h"
#include "WorkspaceManager.h"

#include <QDebug>
#include <QDir>
#include <QProcess>
#include <QRegularExpression>

extern "C" {
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>
#include <dvdread/ifo_read.h>
}

#include "DvdAnalyzer.h"
#include "ChapterItem.h"

DvdReader::DvdReader(QObject *parent) : QObject(parent) {}
DvdReader::~DvdReader() = default;

DvdReader& DvdReader::instance() {
    static DvdReader _instance;
    return _instance;
}

/*!
 * \brief Konvertiert einen 2-Byte DVD-Sprachcode in einen sauberen QString.
 */
QString DvdReader::convertLanguageCode(const char langCode[2]) const {
    if (!langCode || (langCode[0] == '\0' && langCode[0] == 32 && langCode[1] == '\0')) {
        return "und";
    }
    char buf[3] = { langCode[0], langCode[1], '\0' };
    QString lang = QString::fromLocal8Bit(buf).trimmed();
    if (lang.isEmpty() || lang == "\0\0" || lang.length() < 2) {
        return "und";
    }
    return lang.toLower();
}

/*!
 * \brief Ermittelt den aktuellen System-Mountpunkt für optische Laufwerke.
 */
QString DvdReader::getSystemMountPoint() {
    QProcess process;
    process.start("findmnt", QStringList() << "-n" << "-r" << "-o" << "TARGET,SOURCE");

    if (!process.waitForFinished(1000)) {
        qDebug() << "[AutoDetect] Fehler: findmnt Timeout!";
        return "";
    }

    QString output = QString::fromUtf8(process.readAllStandardOutput());
    QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    for (const QString &line : lines) {
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 2) continue;

        QString target = parts[0];
        QString source = parts[1];

        if (target.startsWith("/media/") || target.startsWith("/mnt/")) {
            bool isOpticalDevice = source.contains("sr") || source.contains("cdrom") || source.contains("dvd");
            bool hasVideoTs = QDir(target + "/VIDEO_TS").exists() || QDir(target + "/video_ts").exists();

            if (isOpticalDevice || hasVideoTs) {
                qDebug() << "[AutoDetect] TREFFER! Laufwerk gefunden:" << target;
                return target;
            }
        }
    }
    return "";
}

QString DvdReader::resolveDvdPath(const QString &inputPath) const {
    if (inputPath.startsWith("/media/") || inputPath.startsWith("/mnt/")) {
        QProcess process;
        process.start("findmnt", QStringList() << "-n" << "-o" << "SOURCE" << inputPath);
        process.waitForFinished(300);

        QString device = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
        if (!device.isEmpty() && device.startsWith("/dev/")) {
            return device;
        }
    }
    return inputPath;
}

QString DvdReader::convertDvdTimeToQString(const dvd_time_t &dvdTime) const {
    auto bcdToDec = [](unsigned char val) {
        return ((val >> 4) * 10) + (val & 0x0f);
    };

    int hours   = bcdToDec(dvdTime.hour);
    int minutes = bcdToDec(dvdTime.minute);
    int seconds = bcdToDec(dvdTime.second);

    return tr("%1:%2:%3")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

bool DvdReader::openAndParseDvd(const QString &strDevicePath) {
    QTextStream *stream = WorkspaceManager::instance().beginRunLog("DvdReader");
    int logLevel = WorkspaceManager::instance().getSettingsLogLevel();

    if (stream && logLevel >= 1) {
        *stream << "[INFO] === openAndParseDvd GESETZT === Pfad: " << strDevicePath << "\n";
        stream->flush();
    }

    qWarning() << "[DvdReader] openAndParseDvd gestartet. strDevicePath:" << strDevicePath;

    QString resolvedPath = resolveDvdPath(strDevicePath);
    QByteArray pathBytes = resolvedPath.toLocal8Bit();
    const char *path = pathBytes.constData();

    QString outDvdTitle;
    QVector<TitleItem> outTitles;

    dvd_reader_t *dvd = DVDOpen(path);
    if (!dvd) {
        dvd = DVDOpen("/dev/sr0");
    }

    if (!dvd) {
        WorkspaceManager::instance().endRunLog();
        outDvdTitle = tr("Fehler beim Öffnen");
        emit dvdParsed(outDvdTitle, outTitles);
        return false;
    }

    char volName[32] = {0};
    unsigned char vu[32] = {0};
    QString dvdLabel = "";

    DVDUDFVolumeInfo(dvd, volName, sizeof(volName), vu, sizeof(vu));
    if (volName[0] != '\0') {
        dvdLabel = QString::fromUtf8(volName).trimmed();
    }

    if (dvdLabel.isEmpty()) {
        memset(volName, 0, sizeof(volName));
        memset(vu, 0, sizeof(vu));
        DVDISOVolumeInfo(dvd, volName, sizeof(volName), vu, sizeof(vu));
        if (volName[0] != '\0') {
            dvdLabel = QString::fromUtf8(volName).trimmed();
        }
    }

    ifo_handle_t *ifo = ifoOpen(dvd, 0);
    if (!ifo) {
        DVDClose(dvd);
        WorkspaceManager::instance().endRunLog();
        outDvdTitle = !dvdLabel.isEmpty() ? dvdLabel : tr("Fehler: IFO nicht lesbar");
        emit dvdParsed(outDvdTitle, outTitles);
        return false;
    }

    outTitles.clear();
    int numVts = ifo->vmgi_mat ? ifo->vmgi_mat->vmg_nr_of_title_sets : 0;
    int titleCounter = 1;

    for (int vtsNumber = 1; vtsNumber <= numVts; ++vtsNumber) {
        ifo_handle_t *vts_ifo = ifoOpen(dvd, vtsNumber);
        if (!vts_ifo) continue;

        TitleItem titleItem;
        titleItem.titleNumber = titleCounter;
        titleItem.sizeInfo = tr("[VTS %1]").arg(vtsNumber);

        // --- 1. Audio-Streams aus vtsi_mat auslesen ---
        QVector<AudioStreamInfo> vtsAudioStreams;
        if (vts_ifo->vtsi_mat) {
            int numAudio = vts_ifo->vtsi_mat->nr_of_vts_audio_streams;
            for (int a = 0; a < numAudio && a < 8; ++a) {
                AudioStreamInfo audio;
                audio.streamId = a;
                audio.audioFormat = vts_ifo->vtsi_mat->vts_audio_attr[a].audio_format;
                audio.channels = vts_ifo->vtsi_mat->vts_audio_attr[a].channels + 1;
                audio.sampleRate = 48000;

                unsigned short lang = vts_ifo->vtsi_mat->vts_audio_attr[a].lang_code;
                audio.languageCode[0] = (lang >> 8) & 0xFF;
                audio.languageCode[1] = lang & 0xFF;
                audio.language = convertLanguageCode(audio.languageCode);

                vtsAudioStreams.append(audio);
            }
        }

        // --- 2. Untertitel-Streams aus vtsi_mat auslesen ---
        QVector<SubtitleStreamInfo> vtsSubStreams;
        if (vts_ifo->vtsi_mat && vts_ifo->vtsi_mat->nr_of_vts_subp_streams > 0) {
            int numSubs = vts_ifo->vtsi_mat->nr_of_vts_subp_streams;
            for (int s = 0; s < numSubs && s < 32; ++s) {
                SubtitleStreamInfo sub;
                sub.streamId = s;

                unsigned short lang = vts_ifo->vtsi_mat->vts_subp_attr[s].lang_code;
                sub.languageCode[0] = (lang >> 8) & 0xFF;
                sub.languageCode[1] = lang & 0xFF;
                sub.language = convertLanguageCode(sub.languageCode); // <-- Hier wird die Sprache nun für Untertitel ermittelt!

                vtsSubStreams.append(sub);
            }
        }

        // --- 3. Iteration über ALLE PGCs (Program Chains) dieses VTS ---
        if (vts_ifo->vts_pgcit) {
            int numPgcs = vts_ifo->vts_pgcit->nr_of_pgci_srp;

            for (int p = 0; p < numPgcs; ++p) {
                ProgramChainItem pgcItem;
                pgcItem.pgcNumber = p + 1;

                AngleItem angleItem;
                angleItem.angleNumber = 1;
                angleItem.audioStreams = vtsAudioStreams;
                angleItem.subtitleStreams = vtsSubStreams;

                auto pgc = vts_ifo->vts_pgcit->pgci_srp[p].pgc;
                if (pgc) {
                    angleItem.duration = convertDvdTimeToQString(pgc->playback_time);

                    if (pgc->cell_playback) {
                        for (int cellIdx = 0; cellIdx < pgc->nr_of_cells; ++cellIdx) {
                            CellSectorRange range;
                            range.firstSector = pgc->cell_playback[cellIdx].first_sector;
                            range.lastSector = pgc->cell_playback[cellIdx].last_sector;
                            angleItem.cellSectors.append(range);
                        }
                    }

                    int numChapters = pgc->nr_of_programs;
                    auto bcdTimeToSeconds = [](const dvd_time_t &t) {
                        auto bcd = [](unsigned char val) { return ((val >> 4) * 10) + (val & 0x0f); };
                        return bcd(t.hour) * 3600 + bcd(t.minute) * 60 + bcd(t.second);
                    };

                    auto secondsToDvdTest = [](int totalSec) {
                        dvd_time_t dt;
                        int h = totalSec / 3600;
                        int m = (totalSec % 3600) / 60;
                        int s = totalSec % 60;
                        auto decToBcd = [](int val) { return static_cast<unsigned char>(((val / 10) << 4) | (val % 10)); };
                        dt.hour = decToBcd(h);
                        dt.minute = decToBcd(m);
                        dt.second = decToBcd(s);
                        dt.frame_u = 0;
                        return dt;
                    };

                    for (int c = 1; c <= numChapters; ++c) {
                        int startCell = pgc->program_map[c - 1];
                        int accumulatedSeconds = 0;

                        for (int cellIdx = 0; cellIdx < (startCell - 1) && cellIdx < pgc->nr_of_cells; ++cellIdx) {
                            if (pgc->cell_playback) {
                                accumulatedSeconds += bcdTimeToSeconds(pgc->cell_playback[cellIdx].playback_time);
                            }
                        }

                        QString startTimeStr = convertDvdTimeToQString(secondsToDvdTest(accumulatedSeconds));
                        int startFrame = accumulatedSeconds * 25;

                        angleItem.chapters.append(new ChapterItem(
                            c,
                            startTimeStr.isEmpty() ? "00:00:00" : startTimeStr,
                            startFrame,
                            tr("Kapitel %1").arg(c),
                            nullptr
                            ));
                    }
                }

                pgcItem.angles.append(angleItem);
                titleItem.pgcs.append(pgcItem);
            }
        }

        ifoClose(vts_ifo);

        if (!titleItem.pgcs.isEmpty()) {
            outTitles.append(titleItem);
            titleCounter++;
        }
    }

    outDvdTitle = !dvdLabel.isEmpty() ? dvdLabel : tr("DVD_VIDEO_%1_TITEL").arg(outTitles.size());

    m_dvdTitle = outDvdTitle;
    m_dvdPath = strDevicePath;
    m_parsedTitles = outTitles;

    ifoClose(ifo);
    DVDClose(dvd);

    WorkspaceManager::instance().endRunLog();
    emit dvdParsed(outDvdTitle, outTitles);

    return true;
}