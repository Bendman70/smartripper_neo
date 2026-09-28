#include "DvdReader.h"
#include "LanguageUtils.h"
#include "DvdAnalyzer.h"
#include <QDebug>
#include <QDir>
#include <QProcess>
#include <QRegularExpression>

extern "C" {
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>
#include <dvdread/ifo_read.h>
}

DvdReader::DvdReader() = default;
DvdReader::~DvdReader() = default;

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

QString DvdReader::resolveDvdPath(const QString &inputPath) {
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

    return QString("%1:%2:%3")
        .arg(hours, 2, 10, QChar('0'))
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

QString DvdReader::decodeAudioType(int format, int channels) const {
    QString typeStr;
    switch (format) {
    case 0: typeStr = "AC3"; break;
    case 2: case 3: typeStr = "MPEG"; break;
    case 6: typeStr = "DTS"; break;
    case 7: typeStr = "LPCM"; break;
    default: typeStr = "Audio"; break;
    }

    if (channels > 0) {
        typeStr += QString("(%1Ch)").arg(channels);
    }
    return typeStr;
}

bool DvdReader::openAndParseDvd(const QString &strDevicePath, QVector<TitleItem> &outTitles, QString &outDvdTitle) {
    QString resolvedPath = resolveDvdPath(strDevicePath);
    QByteArray pathBytes = resolvedPath.toLocal8Bit();
    const char *path = pathBytes.constData();

    dvd_reader_t *dvd = DVDOpen(path);
    if (!dvd) {
        dvd = DVDOpen("/dev/sr0");
    }

    if (!dvd) {
        outDvdTitle = "Fehler beim Öffnen";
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
        outDvdTitle = !dvdLabel.isEmpty() ? dvdLabel : "Fehler: IFO nicht lesbar";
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
        titleItem.sizeInfo = QString("[VTS %1]").arg(vtsNumber);

        QVector<AudioStreamInfo> vtsAudioStreams;
        AudioStreamInfo defaultAudio;
        defaultAudio.streamId = 0;
        defaultAudio.audioFormat = 0;
        defaultAudio.channels = 6;
        defaultAudio.sampleRate = 48000;
        defaultAudio.languageCode[0] = 'd';
        defaultAudio.languageCode[1] = 'e';
        vtsAudioStreams.append(defaultAudio);

        QVector<SubtitleStreamInfo> vtsSubStreams;
        SubtitleStreamInfo defaultSub;
        defaultSub.streamId = 0;
        defaultSub.languageCode[0] = 'd';
        defaultSub.languageCode[1] = 'e';
        vtsSubStreams.append(defaultSub);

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

                    int numChapters = pgc->nr_of_programs;
                    for (int c = 1; c <= numChapters; ++c) {
                        angleItem.chapters.append({c, true, "00:00:00"});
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

    if (outTitles.isEmpty()) {
        TitleItem titleItem;
        titleItem.titleNumber = 1;
        titleItem.sizeInfo = "[DVD]";
        ProgramChainItem pgcItem;
        pgcItem.pgcNumber = 1;
        AngleItem angleItem;
        angleItem.angleNumber = 1;

        AudioStreamInfo defaultAudio;
        defaultAudio.streamId = 0;
        defaultAudio.audioFormat = 0;
        defaultAudio.channels = 2;
        defaultAudio.sampleRate = 48000;
        defaultAudio.languageCode[0] = 'd';
        defaultAudio.languageCode[1] = 'e';
        angleItem.audioStreams.append(defaultAudio);

        SubtitleStreamInfo defaultSub;
        defaultSub.streamId = 0;
        defaultSub.languageCode[0] = 'd';
        defaultSub.languageCode[1] = 'e';
        angleItem.subtitleStreams.append(defaultSub);

        angleItem.chapters.append({1, true, "00:00:00"});
        pgcItem.angles.append(angleItem);
        titleItem.pgcs.append(pgcItem);
        outTitles.append(titleItem);
    }

    outDvdTitle = !dvdLabel.isEmpty() ? dvdLabel : QString("DVD_VIDEO_%1_TITEL").arg(outTitles.size());

    ifoClose(ifo);
    DVDClose(dvd);

    return true;
}