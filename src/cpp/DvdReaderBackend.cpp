#include "DvdReaderBackend.h"
#include "TitleTreeModel.h"
#include "ChapterModel.h"
#include "CombinedStreamModel.h"
#include <QDebug>
#include <QByteArray>
#include <QDir>
#include <QProcess>
#include <QRegularExpression>
#include <QStringListModel>

#include "LanguageUtils.h"
#include "DvdAnalyzer.h"

extern "C" {
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>
#include <dvdread/ifo_read.h>
}

DvdReaderBackend::DvdReaderBackend(QObject *parent) : QObject(parent), strDvdTitle("Keine DVD geladen") {
    // Hier initialisieren wir die Modelle (SubtitleStreamModel wurde komplett entfernt)
    m_titleModel = new TitleTreeModel(this);
    m_chapterModel = new ChapterModel(this);
    m_streamModel = new CombinedStreamModel(this);
}

QAbstractListModel* DvdReaderBackend::titleModel() const {
    return m_titleModel;
}

ChapterModel* DvdReaderBackend::chapterModel() const {
    return m_chapterModel;
}

void DvdReaderBackend::selectTitleOrAngle(int titleIndex, int pgcIndex, int angleIndex) {
    qDebug() << "Ausgewählt - Title:" << titleIndex << "PGC:" << pgcIndex << "Angle:" << angleIndex;

    QVector<ChapterItem> targetChapters;

    // 1. Den korrekten Title über die titleNumber suchen
    auto titleIt = std::find_if(m_dvdTitles.begin(), m_dvdTitles.end(), [titleIndex](const TitleItem &t) {
        return t.titleNumber == titleIndex;
    });

    if (titleIt != m_dvdTitles.end()) {
        // 2. Die korrekte PGC innerhalb dieses Titels suchen
        auto pgcIt = std::find_if(titleIt->pgcs.begin(), titleIt->pgcs.end(), [pgcIndex](const ProgramChainItem &p) {
            return p.pgcNumber == pgcIndex;
        });

        if (pgcIt != titleIt->pgcs.end()) {
            // 3. Den korrekten Angle suchen
            int targetAngle = (angleIndex > 0) ? angleIndex : 1;
            auto angleIt = std::find_if(pgcIt->angles.begin(), pgcIt->angles.end(), [targetAngle](const AngleItem &a) {
                return a.angleNumber == targetAngle;
            });

            if (angleIt == pgcIt->angles.end() && !pgcIt->angles.isEmpty()) {
                angleIt = pgcIt->angles.begin();
            }

            if (angleIt != pgcIt->angles.end()) {
                for (const auto &chap : angleIt->chapters) {
                    ChapterItem item;
                    item.chapterNumber = chap.chapterNumber;
                    item.duration = chap.duration;
                    item.isChecked = true;
                    targetChapters.append(item);
                }
                loadStreamsForAngle(*angleIt);
            }
        }
    }

    if (m_chapterModel) {
        m_chapterModel->setChapters(targetChapters);
    }

    emit requestTreeSelection(titleIndex, pgcIndex, angleIndex);
}

void DvdReaderBackend::loadStreamsForAngle(const AngleItem &angleItem) {
    // ==========================================
    // Kombiniertes Modell für die linke Listbox aufbauen
    // Reihenfolge: 1. Video, 2. Audio, 3. Untertitel
    // ==========================================
    m_combinedStreams.clear();

    // A) Video-Stream
    m_combinedStreams.append({
        true,
        "VIDEO",
        "Main",
        "Video",
        "MPEG-2 (720x576)",
        "16:9",
        "",
        false,
        0
    });

    // B) Sortierte Audio-Spuren direkt aus dem AngleItem einfügen
    for (int i = 0; i < angleItem.audioStreams.size(); ++i) {
        const auto &audio = angleItem.audioStreams[i];

        QString streamIdHex = QString("0x8%1").arg(audio.streamId, 1, 16, QChar('0')).toUpper();

        QByteArray codeBytes(audio.languageCode, 2);
        QString langCode = QString::fromLatin1(codeBytes).trimmed().toLower();
        if (langCode.isEmpty()) langCode = "de";
        QString langName = LanguageUtils::getLanguageName(langCode);

        QString audioTypeStr = decodeAudioType(audio.audioFormat, audio.channels);
        QString sampleRateStr = QString("%1 Hz").arg(audio.sampleRate);

        m_combinedStreams.append({
            (i == 0), // Erste Tonspur standardmäßig aktivieren
            "AUDIO",
            streamIdHex,
            langName,
            audioTypeStr,
            sampleRateStr,
            "",
            false,
            i // Original-Index für die DVD-Quelle
        });
    }

    // C) Untertitel-Streams direkt aus dem AngleItem einfügen
    for (int i = 0; i < angleItem.subtitleStreams.size(); ++i) {
        const auto &sub = angleItem.subtitleStreams[i];

        QString streamIdHex = QString("0x2%1").arg(sub.streamId, 1, 16, QChar('0')).toUpper();

        QByteArray codeBytes(sub.languageCode, 2);
        QString langCode = QString::fromLatin1(codeBytes).trimmed().toLower();
        if (langCode.isEmpty()) langCode = "de";
        QString langName = LanguageUtils::getLanguageName(langCode);

        m_combinedStreams.append({
            false, // Untertitel standardmäßig aus
            "SUB",
            streamIdHex,
            langName,
            "Untertitel",
            "",
            "",
            false,
            i
        });
    }

    // Fallback, falls keine Untertitel im Angle gefunden wurden
    if (angleItem.subtitleStreams.isEmpty()) {
        m_combinedStreams.append({
            false,
            "SUB",
            "0x20",
            "Deutsch",
            "Untertitel",
            "",
            "",
            false,
            0
        });
    }

    if (m_streamModel) {
        m_streamModel->setStreams(m_combinedStreams);
    }
    emit combinedStreamModelChanged();
}

void DvdReaderBackend::loadDvdData() {
    updateTreeModelNodes();
}

QString DvdReaderBackend::getDvdTitle() const {
    return strDvdTitle;
}

QString DvdReaderBackend::getSystemMountPoint() {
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

QString resolveDvdPath(const QString &inputPath) {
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

void DvdReaderBackend::updateTreeModelNodes() {
    QVector<TitleTreeNode> nodes;

    int totalTitles = m_dvdTitles.size();
    for (int t = 0; t < totalTitles; ++t) {
        const auto &title = m_dvdTitles[t];
        int tIdx = t + 1;

        bool hasPgs = !title.pgcs.isEmpty();
        bool isLastTitle = (t == totalTitles - 1);

        nodes.append({
            QString("Title %1").arg(tIdx),
            title.sizeInfo,
            0, true, hasPgs, true, false, isLastTitle,
            tIdx, -1, -1
        });

        int totalPgcs = title.pgcs.size();
        for (int p = 0; p < totalPgcs; ++p) {
            const auto &pgc = title.pgcs[p];
            int pIdx = p + 1;

            bool hasAngles = !pgc.angles.isEmpty();
            bool isLastPgc = (p == totalPgcs - 1);

            nodes.append({
                QString("Program Chain %1").arg(pIdx),
                "",
                1, false, hasAngles, true, false, isLastPgc,
                tIdx, pIdx, -1
            });

            int totalAngles = pgc.angles.size();
            for (int a = 0; a < totalAngles; ++a) {
                const auto &angle = pgc.angles[a];
                int aIdx = a + 1;
                bool isLastAngle = (a == totalAngles - 1);

                nodes.append({
                    QString("Angle %1").arg(aIdx),
                    angle.duration,
                    2, false, false, true, false, isLastAngle,
                    tIdx, pIdx, aIdx
                });
            }
        }
    }

    auto *treeModel = qobject_cast<TitleTreeModel*>(m_titleModel);
    if (treeModel) {
        treeModel->setSourceNodes(nodes);
    }
}

QString DvdReaderBackend::convertDvdTimeToQString(const dvd_time_t &dvdTime) const {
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

bool DvdReaderBackend::openAndParseDvd(const QString &strDevicePath) {
    QString resolvedPath = resolveDvdPath(strDevicePath);
    QByteArray pathBytes = resolvedPath.toLocal8Bit();
    const char *path = pathBytes.constData();

    dvd_reader_t *dvd = DVDOpen(path);
    if (!dvd) {
        dvd = DVDOpen("/dev/sr0");
    }

    if (!dvd) {
        strDvdTitle = "Fehler beim Öffnen";
        emit dvdTitleChanged();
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
        strDvdTitle = !dvdLabel.isEmpty() ? dvdLabel : "Fehler: IFO nicht lesbar";
        emit dvdTitleChanged();
        return false;
    }

    m_dvdTitles.clear();

    int numVts = ifo->vmgi_mat ? ifo->vmgi_mat->vmg_nr_of_title_sets : 0;
    int titleCounter = 1;

    for (int vtsNumber = 1; vtsNumber <= numVts; ++vtsNumber) {
        ifo_handle_t *vts_ifo = ifoOpen(dvd, vtsNumber);
        if (!vts_ifo) continue;

        TitleItem titleItem;
        titleItem.titleNumber = titleCounter;
        titleItem.sizeInfo = QString("[VTS %1]").arg(vtsNumber);

        // Standard-Stream-Definitionen für dieses VTS vorbereiten,
        // damit die Benutzeroberfläche sofort befüllt wird.
        QVector<AudioStreamInfo> vtsAudioStreams;
        AudioStreamInfo defaultAudio;
        defaultAudio.streamId = 0;
        defaultAudio.audioFormat = 0; // AC3
        defaultAudio.channels = 6;    // 5.1 Surround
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

        // Program Chains (PGCs) & Angles durchlaufen
        if (vts_ifo->vts_pgcit) {
            int numPgcs = vts_ifo->vts_pgcit->nr_of_pgci_srp;

            for (int p = 0; p < numPgcs; ++p) {
                ProgramChainItem pgcItem;
                pgcItem.pgcNumber = p + 1;

                AngleItem angleItem;
                angleItem.angleNumber = 1;

                // Streams zuweisen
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
            m_dvdTitles.append(titleItem);
            titleCounter++;
        }
    }

    if (m_dvdTitles.isEmpty()) {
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
        m_dvdTitles.append(titleItem);
    }

    strDvdTitle = !dvdLabel.isEmpty() ? dvdLabel : QString("DVD_VIDEO_%1_TITEL").arg(m_dvdTitles.size());

    updateTreeModelNodes();
    emit dvdTitleChanged();

    DvdAnalyzer::OperationMode detectedMode = DvdAnalyzer::determineOperationMode(m_dvdTitles);
    setOperationMode(static_cast<OperationMode>(detectedMode));

    if (detectedMode == DvdAnalyzer::ModeMovie) {
        DvdAnalyzer::MainFeature mainFeature = DvdAnalyzer::findBestMainFeature(m_dvdTitles);
        selectTitleOrAngle(mainFeature.titleNumber, mainFeature.pgcNumber, mainFeature.angleNumber);
    }
    else if (detectedMode == DvdAnalyzer::ModeSeries) {
        DvdAnalyzer::MainFeature firstEpisode = DvdAnalyzer::findFirstSeriesEpisode(m_dvdTitles);
        selectTitleOrAngle(firstEpisode.titleNumber, firstEpisode.pgcNumber, firstEpisode.angleNumber);
    }

    ifoClose(ifo);
    DVDClose(dvd);

    return true;
}

void DvdReaderBackend::parseDvdMetadata(const QString &mountPath) {
    emit appendToConsole("[INFO] Starte IFO-Analyse für Pfad: " + mountPath);
}

QString DvdReaderBackend::decodeAudioType(int format, int channels) const {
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

void DvdReaderBackend::setOperationMode(int mode) {
    if (m_operationMode != mode) {
        m_operationMode = mode;
        qDebug() << "[Backend] Operation Mode gewechselt zu:" << m_operationMode;
    }
}

void DvdReaderBackend::selectStreamForFilters(int index) {
    qDebug() << "-> Klick empfangen für Index:" << index;

    if (m_streamModel) {
        m_streamModel->selectStream(index);
        m_combinedStreams = m_streamModel->streams();
    }

    if (index < 0 || index >= m_combinedStreams.size())
        return;

    QString streamType = m_combinedStreams[index].streamType;
    if (m_filterManager) {
        m_filterManager->setActiveStream(index, streamType);
    }
}

void DvdReaderBackend::prepareFilterOptionsForActiveStream() {
    m_filterManager->prepareOptions();
}

void DvdReaderBackend::addFilterToActiveStream(const QString &filterId) {
    m_filterManager->addFilter(filterId);
}

void DvdReaderBackend::removeSelectedFilter(int filterIndex) {
    m_filterManager->removeFilter(filterIndex);
}

QString DvdReaderBackend::buildCompleteFilterGraph() {
    QStringList graphSegments;

    for (int i = 0; i < m_combinedStreams.size(); ++i) {
        const auto &stream = m_combinedStreams[i];
        if (!stream.isChecked) continue;

        QString segment;
        if (stream.streamType == "VIDEO") {
            segment = m_filterManager->generateFilterGraphSegment(i, "[0:v:0]", "[v_out]");
        }
        else if (stream.streamType == "AUDIO") {
            QString inLabel = QString("[0:a:%1]").arg(stream.originalIndex);
            QString outLabel = QString("[a_out%1]").arg(i);

            segment = m_filterManager->generateFilterGraphSegment(i, inLabel, outLabel);
        }

        if (!segment.isEmpty()) {
            graphSegments.append(segment);
        }
    }

    return graphSegments.join(";");
}
