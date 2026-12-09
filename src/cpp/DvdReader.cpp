#include "DvdReader.h"
#include "WorkspaceManager.h"

#include <QDebug>
#include <QDir>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>

extern "C" {
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>
#include <dvdread/ifo_read.h>
}

#include "ChapterItem.h"

DvdReader::DvdReader(QObject *parent) : QObject(parent) {}
DvdReader::~DvdReader() = default;

QString DvdReader::convertLanguageCode(const char langCode[2]) const {
    return DvdNative::languageCodeToString(langCode);
}

DvdDiscNode DvdReader::snapshotDiscTree() const {
    QMutexLocker<QRecursiveMutex> locker(&m_treeMutex);
    return m_discTree;
}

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

/*!
 * \brief Prüft direkt auf den IFO-Rohdaten, ob ein VTS multiple PGCs mit identischer Laufzeit aufweist (Kopierschutz).
 */
bool DvdReader::checkHardcoreForVts(ifo_handle_t *vts_ifo) const {
    if (!vts_ifo || !vts_ifo->vts_pgcit) return false;

    int numPgcs = vts_ifo->vts_pgcit->nr_of_pgci_srp;
    if (numPgcs <= 1) return false;

    int firstDuration = -1;
    int matchingDurationCount = 0;

    auto bcdToSec = [](const dvd_time_t &t) {
        auto bcd = [](unsigned char val) { return ((val >> 4) * 10) + (val & 0x0f); };
        return bcd(t.hour) * 3600 + bcd(t.minute) * 60 + bcd(t.second);
    };

    for (int p = 0; p < numPgcs; ++p) {
        auto pgc = vts_ifo->vts_pgcit->pgci_srp[p].pgc;
        if (!pgc) continue;

        int dur = bcdToSec(pgc->playback_time);
        if (dur > 0) {
            if (firstDuration == -1) {
                firstDuration = dur;
            } else if (qAbs(dur - firstDuration) < 5) {
                matchingDurationCount++;
            }
        }
    }

    if (matchingDurationCount >= 2) {
        QTextStream *stream = WorkspaceManager::instance().logStream();
        int logLevel = WorkspaceManager::instance().getSettingsLogLevel();
        QString msg = tr("[DvdReader] Hardcore-Struktur (Kopierschutz) anhand von IFO-PGCs erkannt!");
        qDebug() << qPrintable(msg);
        if (stream && logLevel >= 1) {
            *stream << "[INFO] " << msg << "\n";
            stream->flush();
        }
        return true;
    }

    return false;
}

bool DvdReader::openAndParseDvd(const QString &strDevicePath) {
    QMutexLocker<QRecursiveMutex> treeLocker(&m_treeMutex);

    QTextStream *stream = WorkspaceManager::instance().beginRunLog("DvdReader");
    int logLevel = WorkspaceManager::instance().getSettingsLogLevel();

    if (stream && logLevel >= 1) {
        *stream << "[INFO] === openAndParseDvd GESTARTET (Radikaler IFO-Filter) === Pfad: " << strDevicePath << "\n";
        stream->flush();
    }

    m_discTree.clear();
    m_parsedTitles.clear();

    QString resolvedPath = resolveDvdPath(strDevicePath);
    QByteArray pathBytes = resolvedPath.toLocal8Bit();
    const char *path = pathBytes.constData();

    dvd_reader_t *dvd = DVDOpen(path);
    if (!dvd) {
        dvd = DVDOpen("/dev/sr0");
    }

    if (!dvd) {
        WorkspaceManager::instance().endRunLog();
        m_dvdTitle = tr("Fehler beim Öffnen");
        m_discTree.discName = m_dvdTitle;
        emit dvdParsed(m_dvdTitle, m_parsedTitles);
        return false;
    }

    // --- DVD-Name (Root) ermitteln ---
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

    ifo_handle_t *vmg_ifo = ifoOpen(dvd, 0);
    if (!vmg_ifo) {
        DVDClose(dvd);
        WorkspaceManager::instance().endRunLog();
        m_dvdTitle = !dvdLabel.isEmpty() ? dvdLabel : tr("Fehler: IFO nicht lesbar");
        m_discTree.discName = m_dvdTitle;
        emit dvdParsed(m_dvdTitle, m_parsedTitles);
        return false;
    }

    int numVts = vmg_ifo->vmgi_mat ? vmg_ifo->vmgi_mat->vmg_nr_of_title_sets : 0;

    // --- RADIKALER FILTER: Gültige Title-Mappings aus der tt_srpt extrahieren ---
    QSet<QPair<int, int>> validTitleChains;
    if (vmg_ifo->tt_srpt) {
        int numTitles = vmg_ifo->tt_srpt->nr_of_srpts;
        for (int i = 0; i < numTitles; ++i) {
            auto &ttn_trn = vmg_ifo->tt_srpt->title[i];
            int vtsNum = ttn_trn.title_set_nr;
            int vtsTtn = ttn_trn.vts_ttn;

            if (vtsNum <= 0 || vtsNum > numVts || vtsTtn <= 0) {
                continue;
            }

            ifo_handle_t *temp_vts_ifo = ifoOpen(dvd, vtsNum);
            if (!temp_vts_ifo) {
                continue;
            }

            if (temp_vts_ifo->vts_ptt_srpt && vtsTtn <= temp_vts_ifo->vts_ptt_srpt->nr_of_srpts) {
                const auto &pttTitle = temp_vts_ifo->vts_ptt_srpt->title[vtsTtn - 1];
                const int numPtts = pttTitle.nr_of_ptts;
                const int numPgcs = temp_vts_ifo->vts_pgcit ? temp_vts_ifo->vts_pgcit->nr_of_pgci_srp : 0;

                if (numPtts > 0 && pttTitle.ptt && numPgcs > 0) {
                    QVector<DvdNative::PttTarget> targets;
                    targets.reserve(numPtts);
                    for (int pttIdx = 0; pttIdx < numPtts; ++pttIdx) {
                        targets.append({pttTitle.ptt[pttIdx].pgcn, pttTitle.ptt[pttIdx].pgn});
                    }

                    QVector<int> programCounts;
                    programCounts.reserve(numPgcs);
                    for (int pgcIdx = 0; pgcIdx < numPgcs; ++pgcIdx) {
                        const auto pgc = temp_vts_ifo->vts_pgcit->pgci_srp[pgcIdx].pgc;
                        programCounts.append(pgc ? pgc->nr_of_programs : 0);
                    }

                    QStringList pttErrors;
                    const QVector<int> validPgcs = DvdNative::validPgcNumbers(targets, numPgcs, programCounts, &pttErrors);
                    for (const QString &error : pttErrors) {
                        qWarning() << "[DvdReader] VTS" << vtsNum << "TTN" << vtsTtn << ":" << error;
                    }
                    for (int pgcNum : validPgcs) {
                        validTitleChains.insert({vtsNum, pgcNum});
                    }
                }
            }
            ifoClose(temp_vts_ifo);
        }
    }

    int titleCounter = 1;

    auto bcdTimeToSeconds = [](const dvd_time_t &t) {
        auto bcd = [](unsigned char val) { return ((val >> 4) * 10) + (val & 0x0f); };
        return bcd(t.hour) * 3600 + bcd(t.minute) * 60 + bcd(t.second);
    };

    auto secondsToDvdTime = [](int totalSec) {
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

    // --- Iteration über alle VTS (Video Title Sets) ---
    for (int vtsNumber = 1; vtsNumber <= numVts; ++vtsNumber) {
        ifo_handle_t *vts_ifo = ifoOpen(dvd, vtsNumber);
        if (!vts_ifo) continue;

        if (checkHardcoreForVts(vts_ifo)) {
            m_discTree.isHardcore = true;
        }

        DvdTitleNode titleNode;
        titleNode.number = titleCounter;
        titleNode.vtsNumber = vtsNumber;

        TitleItem legacyTitleItem;
        legacyTitleItem.titleNumber = titleCounter;
        legacyTitleItem.sizeInfo = tr("[VTS %1]").arg(vtsNumber);

        VideoStreamInfo vtsVideoInfo;
        if (vts_ifo->vtsi_mat) {
            const auto &vAttr = vts_ifo->vtsi_mat->vts_video_attr;
            vtsVideoInfo.streamId = 0xE0;
            vtsVideoInfo.codec = (vAttr.mpeg_version == 0) ? "MPEG-1" : "MPEG-2";
            vtsVideoInfo.aspectRatio = (vAttr.display_aspect_ratio == 0) ? "4:3" : "16:9";
            vtsVideoInfo.fps = (vAttr.video_format == 0) ? 29.97 : 25.0;
            int baseH = (vAttr.video_format == 0) ? 480 : 576;
            int baseW = 720;
            if (vAttr.picture_size == 1) baseW = 704;
            else if (vAttr.picture_size == 2) baseW = 352;
            else if (vAttr.picture_size == 3) { baseW = 352; baseH /= 2; }
            vtsVideoInfo.width = baseW;
            vtsVideoInfo.height = baseH;
            vtsVideoInfo.delayMs = 0;
        }

        if (vts_ifo->vts_pgcit) {
            int numPgcs = vts_ifo->vts_pgcit->nr_of_pgci_srp;

            for (int p = 0; p < numPgcs; ++p) {
                int pgcNum = p + 1;

                if (!validTitleChains.contains({vtsNumber, pgcNum})) {
                    continue;
                }

                auto pgc = vts_ifo->vts_pgcit->pgci_srp[p].pgc;
                if (!pgc) continue;

                DvdChainNode chainNode;
                chainNode.number = pgcNum;
                chainNode.duration = convertDvdTimeToQString(pgc->playback_time);
                chainNode.videoStream = vtsVideoInfo;

                // Audio-Streams einlesen
                if (vts_ifo->vtsi_mat) {
                    int numAudio = vts_ifo->vtsi_mat->nr_of_vts_audio_streams;
                    for (int a = 0; a < numAudio && a < 8; ++a) {
                        uint16_t audioCtrl = pgc->audio_control[a];
                        if (!(audioCtrl & 0x8000)) continue;

                        int physSubStreamIndex = (audioCtrl >> 8) & 0x07;
                        const auto &aAttr = vts_ifo->vtsi_mat->vts_audio_attr[a];

                        AudioStreamInfo audio;
                        audio.logicalId = a;
                        audio.audioFormat = aAttr.audio_format;
                        audio.channels = aAttr.channels + 1;
                        audio.sampleRate = 48000;
                        audio.delayMs = 0;

                        switch (aAttr.audio_format) {
                        case 0: audio.streamId = 0x80 + physSubStreamIndex; audio.codecName = "AC3"; break;
                        case 2:
                        case 3: audio.streamId = 0xC0 + physSubStreamIndex; audio.codecName = "MP2"; break;
                        case 4: audio.streamId = 0xA0 + physSubStreamIndex; audio.codecName = "LPCM"; break;
                        case 6: audio.streamId = 0x88 + physSubStreamIndex; audio.codecName = "DTS"; break;
                        default: audio.streamId = 0x80 + physSubStreamIndex; audio.codecName = "UNK"; break;
                        }

                        unsigned short lang = aAttr.lang_code;
                        audio.languageCode[0] = (lang >> 8) & 0xFF;
                        audio.languageCode[1] = lang & 0xFF;
                        audio.language = convertLanguageCode(audio.languageCode);

                        chainNode.audioStreams.append(audio);
                    }
                }

                // Subtitle-Streams einlesen
                if (vts_ifo->vtsi_mat && vts_ifo->vtsi_mat->nr_of_vts_subp_streams > 0) {
                    int numSubs = vts_ifo->vtsi_mat->nr_of_vts_subp_streams;
                    for (int s = 0; s < numSubs && s < 32; ++s) {
                        uint32_t subCtrl = pgc->subp_control[s];
                        if (!(subCtrl & 0x80000000)) continue;

                        int physSubIndex = (vtsVideoInfo.aspectRatio == "16:9")
                                               ? ((subCtrl >> 16) & 0x1F)
                                               : ((subCtrl >> 24) & 0x1F);

                        const auto &sAttr = vts_ifo->vtsi_mat->vts_subp_attr[s];

                        SubtitleStreamInfo sub;
                        sub.logicalId = s;
                        sub.streamId = 0x20 + physSubIndex;
                        sub.delayMs = 0;

                        unsigned short lang = sAttr.lang_code;
                        sub.languageCode[0] = (lang >> 8) & 0xFF;
                        sub.languageCode[1] = lang & 0xFF;
                        sub.language = convertLanguageCode(sub.languageCode);

                        chainNode.subtitleStreams.append(sub);
                    }
                }

                // Kapitel & Unterkapitel aufbauen
                int numPrograms = pgc->nr_of_programs;
                QVector<ChapterItem*> legacyChapters;
                QVector<DvdChapterNode> mainChapters;

                int mainChapterCounter = 1;
                int subChapterCounter = 1;

                for (int c = 1; c <= numPrograms; ++c) {
                    int startCell = pgc->program_map[c - 1];
                    int nextStartCell = (c < numPrograms) ? pgc->program_map[c] : (pgc->nr_of_cells + 1);
                    int accumulatedSeconds = 0;

                    for (int cellIdx = 0; cellIdx < (startCell - 1) && cellIdx < pgc->nr_of_cells; ++cellIdx) {
                        if (pgc->cell_playback) {
                            accumulatedSeconds += bcdTimeToSeconds(pgc->cell_playback[cellIdx].playback_time);
                        }
                    }

                    QString startTimeStr = convertDvdTimeToQString(secondsToDvdTime(accumulatedSeconds));
                    int startFrame = accumulatedSeconds * 25;

                    DvdChapterNode chapNode;
                    chapNode.startTime = startTimeStr.isEmpty() ? "00:00:00" : startTimeStr;
                    chapNode.startFrame = startFrame;

                    if (pgc->cell_playback && startCell >= 1 && startCell <= pgc->nr_of_cells) {
                        chapNode.startSector = pgc->cell_playback[startCell - 1].first_sector;
                        int endCellIdx = qMin(nextStartCell - 2, pgc->nr_of_cells - 1);
                        if (endCellIdx >= (startCell - 1)) {
                            chapNode.lastSector = pgc->cell_playback[endCellIdx].last_sector;
                        }
                    }

                    if (numPrograms > 10 && numPrograms % 4 == 0) {
                        int groupSize = 4;
                        int subIdx = (c - 1) % groupSize;

                        if (subIdx == 0) {
                            chapNode.number = mainChapterCounter++;
                            subChapterCounter = 1;
                            mainChapters.append(chapNode);
                        } else if (!mainChapters.isEmpty()) {
                            chapNode.number = subChapterCounter++;
                            mainChapters.last().subChapters.append(chapNode);
                        }
                    } else {
                        chapNode.number = mainChapterCounter++;
                        mainChapters.append(chapNode);
                    }

                    legacyChapters.append(new ChapterItem(
                        c,
                        chapNode.startTime,
                        startFrame,
                        tr("Kapitel %1").arg(c),
                        nullptr
                        ));
                }

                // Laufzeiten berechnen
                auto timeToSec = [](const QString &tStr) {
                    QStringList parts = tStr.split(':');
                    if (parts.size() == 3) return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
                    return 0;
                };
                auto secToTime = [](int totalSec) {
                    if (totalSec < 0) totalSec = 0;
                    int h = totalSec / 3600;
                    int m = (totalSec % 3600) / 60;
                    int s = totalSec % 60;
                    return QString("%1:%2:%3").arg(h, 2, 10, QChar('0')).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
                };

                int totalChainSec = timeToSec(chainNode.duration);
                int numMain = mainChapters.size();
                for (int i = 0; i < numMain; ++i) {
                    int startSec = timeToSec(mainChapters[i].startTime);
                    int nextStartSec = (i + 1 < numMain) ? timeToSec(mainChapters[i + 1].startTime) : totalChainSec;
                    mainChapters[i].duration = secToTime(nextStartSec - startSec);

                    int numSubs = mainChapters[i].subChapters.size();
                    for (int j = 0; j < numSubs; ++j) {
                        int subStartSec = timeToSec(mainChapters[i].subChapters[j].startTime);
                        int nextSubStartSec;
                        if (j + 1 < numSubs) {
                            nextSubStartSec = timeToSec(mainChapters[i].subChapters[j + 1].startTime);
                        } else if (i + 1 < numMain) {
                            nextSubStartSec = timeToSec(mainChapters[i + 1].startTime);
                        } else {
                            nextSubStartSec = totalChainSec;
                        }
                        mainChapters[i].subChapters[j].duration = secToTime(nextSubStartSec - subStartSec);
                    }
                }

                // --- Menü-/PTT-Einsprungpunkte für Kapitel ermitteln (90%-Lösung)[cite: 15] ---
                if (vts_ifo->vts_ptt_srpt) {
                    int globalMenuIdx = 1;
                    int numSrpt = vts_ifo->vts_ptt_srpt->nr_of_srpts;
                    for (int s = 0; s < numSrpt; ++s) {
                        const auto &titlePtt = vts_ifo->vts_ptt_srpt->title[s];
                        int numPtts = titlePtt.nr_of_ptts;
                        if (numPtts <= 0 || !titlePtt.ptt) {
                            continue;
                        }
                        for (int pttIdx = 0; pttIdx < numPtts; ++pttIdx) {
                            int targetPgcn = titlePtt.ptt[pttIdx].pgcn;
                            int targetPg = titlePtt.ptt[pttIdx].pgn;

                            if (targetPgcn <= 0 || targetPg <= 0) {
                                continue;
                            }

                            if (targetPgcn == pgcNum) {
                                chainNode.isMenuTarget = true;
                                if (chainNode.menuOrderIndex == -1) {
                                    chainNode.menuOrderIndex = globalMenuIdx;
                                }

                                if (targetPg >= 1 && targetPg <= mainChapters.size()) {
                                    mainChapters[targetPg - 1].isMenuTarget = true;
                                    mainChapters[targetPg - 1].menuOrderIndex = globalMenuIdx;
                                }
                                globalMenuIdx++;
                            }
                        }
                    }
                }

                chainNode.chapters = mainChapters;

                // Angles aufbauen
                int maxAngles = 1;
                if (pgc->cell_playback) {
                    int currentAngleCount = 0;
                    for (int cellIdx = 0; cellIdx < pgc->nr_of_cells; ++cellIdx) {
                        if (pgc->cell_playback[cellIdx].block_type == BLOCK_TYPE_ANGLE_BLOCK) {
                            currentAngleCount++;
                            if (pgc->cell_playback[cellIdx].block_mode == BLOCK_MODE_LAST_CELL) {
                                if (currentAngleCount > maxAngles) maxAngles = currentAngleCount;
                                currentAngleCount = 0;
                            }
                        }
                    }
                }

                ProgramChainItem legacyPgcItem;
                legacyPgcItem.pgcNumber = pgcNum;

                for (int aIdx = 1; aIdx <= maxAngles; ++aIdx) {
                    DvdAngleNode angleNode;
                    angleNode.number = aIdx;
                    angleNode.duration = chainNode.duration;

                    if (pgc->cell_playback) {
                        for (int cellIdx = 0; cellIdx < pgc->nr_of_cells; ++cellIdx) {
                            CellSectorRange range;
                            range.firstSector = pgc->cell_playback[cellIdx].first_sector;
                            range.lastSector = pgc->cell_playback[cellIdx].last_sector;

                            const quint32 maxSector = vts_ifo->vtsi_mat ? vts_ifo->vtsi_mat->vts_last_sector : 0;
                            const DvdNative::RangeValidation validation = DvdNative::validateRange(range, maxSector);
                            if (!validation.valid) {
                                chainNode.hasInvalidSectorRanges = true;
                                qWarning() << "[DvdReader] Ungueltiger Zellbereich in PGC" << pgcNum
                                           << "Zelle" << cellIdx << ":" << validation.errorMessage;
                                continue;
                            }
                            if (!validation.empty) {
                                angleNode.cellSectors.append(range);
                            }
                        }
                    }

                    chainNode.angles.append(angleNode);

                    AngleItem legacyAngleItem;
                    legacyAngleItem.angleNumber = aIdx;
                    legacyAngleItem.duration = chainNode.duration;
                    legacyAngleItem.cellSectors = angleNode.cellSectors;
                    legacyAngleItem.audioStreams = chainNode.audioStreams;
                    legacyAngleItem.subtitleStreams = chainNode.subtitleStreams;
                    legacyAngleItem.chapters = legacyChapters;
                    legacyPgcItem.angles.append(legacyAngleItem);
                }

                titleNode.chains.append(chainNode);
                legacyTitleItem.pgcs.append(legacyPgcItem);
            }
        }

        ifoClose(vts_ifo);

        if (!titleNode.chains.isEmpty()) {
            m_discTree.titles.append(titleNode);
            m_parsedTitles.append(legacyTitleItem);
            titleCounter++;
        }
    }

    ifoClose(vmg_ifo);
    DVDClose(dvd);

    QString finalDiscName = !dvdLabel.isEmpty() ? dvdLabel : tr("DVD_VIDEO_%1_TITEL").arg(m_discTree.titles.size());
    m_discTree.discName = finalDiscName;
    m_discTree.devicePath = strDevicePath;

    m_dvdTitle = finalDiscName;
    m_dvdPath = strDevicePath;

    dumpTreeToDebug();

    WorkspaceManager::instance().endRunLog();

    emit dvdTitleChanged();
    emit discTreeReady(m_discTree.discName);
    emit dvdParsed(m_dvdTitle, m_parsedTitles);

    return true;
}

QVector<int> DvdReader::getTitleNumbers() const {
    QVector<int> numbers;
    numbers.reserve(m_discTree.titles.size());
    for (const auto &t : m_discTree.titles) {
        numbers.append(t.number);
    }
    return numbers;
}

const DvdTitleNode* DvdReader::getTitle(int titleNumber) const {
    for (const auto &t : m_discTree.titles) {
        if (t.number == titleNumber) return &t;
    }
    return nullptr;
}

QVector<int> DvdReader::getChainNumbers(int titleNumber) const {
    QVector<int> numbers;
    const DvdTitleNode *title = getTitle(titleNumber);
    if (!title) return numbers;

    numbers.reserve(title->chains.size());
    for (const auto &c : title->chains) {
        numbers.append(c.number);
    }
    return numbers;
}

const DvdChainNode* DvdReader::getChain(int titleNumber, int chainNumber) const {
    const DvdTitleNode *title = getTitle(titleNumber);
    if (!title) return nullptr;

    for (const auto &c : title->chains) {
        if (c.number == chainNumber) return &c;
    }
    return nullptr;
}

VideoStreamInfo DvdReader::getVideoStream(int titleNumber, int chainNumber) const {
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    return chain ? chain->videoStream : VideoStreamInfo{};
}

QVector<AudioStreamInfo> DvdReader::getAudioStreams(int titleNumber, int chainNumber) const {
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    return chain ? chain->audioStreams : QVector<AudioStreamInfo>{};
}

QVector<SubtitleStreamInfo> DvdReader::getSubtitleStreams(int titleNumber, int chainNumber) const {
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    return chain ? chain->subtitleStreams : QVector<SubtitleStreamInfo>{};
}

void DvdReader::setAudioDelay(int titleNumber, int chainNumber, int streamId, int delayMs) {
    for (auto &t : m_discTree.titles) {
        if (t.number == titleNumber) {
            for (auto &c : t.chains) {
                if (c.number == chainNumber) {
                    for (auto &a : c.audioStreams) {
                        if (a.streamId == streamId || a.logicalId == streamId) {
                            a.delayMs = delayMs;
                            return;
                        }
                    }
                }
            }
        }
    }
}

void DvdReader::setSubtitleDelay(int titleNumber, int chainNumber, int streamId, int delayMs) {
    for (auto &t : m_discTree.titles) {
        if (t.number == titleNumber) {
            for (auto &c : t.chains) {
                if (c.number == chainNumber) {
                    for (auto &s : c.subtitleStreams) {
                        if (s.streamId == streamId || s.logicalId == streamId) {
                            s.delayMs = delayMs;
                            return;
                        }
                    }
                }
            }
        }
    }
}

QVector<DvdChapterNode> DvdReader::getChapters(int titleNumber, int chainNumber) const {
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    return chain ? chain->chapters : QVector<DvdChapterNode>{};
}

QVector<int> DvdReader::getChapterNumbers(int titleNumber, int chainNumber) const {
    QVector<int> numbers;
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    if (!chain) return numbers;

    numbers.reserve(chain->chapters.size());
    for (const auto &ch : chain->chapters) {
        numbers.append(ch.number);
    }
    return numbers;
}

QVector<int> DvdReader::getAngleNumbers(int titleNumber, int chainNumber) const {
    QVector<int> numbers;
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    if (!chain) return numbers;

    numbers.reserve(chain->angles.size());
    for (const auto &a : chain->angles) {
        numbers.append(a.number);
    }
    return numbers;
}

const DvdAngleNode* DvdReader::getAngle(int titleNumber, int chainNumber, int angleNumber) const {
    const DvdChainNode *chain = getChain(titleNumber, chainNumber);
    if (!chain) return nullptr;

    for (const auto &a : chain->angles) {
        if (a.number == angleNumber) return &a;
    }
    return nullptr;
}

void DvdReader::dumpTreeToDebug() const {
    qDebug().noquote() << "==================================================";
    qDebug().noquote() << "[DvdReader Tree - Menü-Simuliert & Gefiltert] ROOT (DVD):" << m_discTree.discName << "(" << m_discTree.devicePath << ") | Hardcore:" << (m_discTree.isHardcore ? "JA" : "NEIN");

    for (const auto &title : m_discTree.titles) {
        qDebug().noquote() << QString("  +-- Title %1 (VTS %2)").arg(title.number).arg(title.vtsNumber);

        for (const auto &chain : title.chains) {
            qDebug().noquote() << QString("        +-- Chain %1 (Dauer: %2 | Menü-Target: %3 | OrderIndex: %4)").arg(chain.number).arg(chain.duration).arg(chain.isMenuTarget ? "JA" : "NEIN").arg(chain.menuOrderIndex);

            qDebug().noquote() << QString("              |-- Video: ID 0x%1 | %2 %3x%4 (%5) @ %6 fps")
                                      .arg(chain.videoStream.streamId, 2, 16, QChar('0'))
                                      .arg(chain.videoStream.codec)
                                      .arg(chain.videoStream.width)
                                      .arg(chain.videoStream.height)
                                      .arg(chain.videoStream.aspectRatio)
                                      .arg(chain.videoStream.fps);

            for (const auto &a : chain.audioStreams) {
                qDebug().noquote() << QString("              |-- Audio #%1: ID 0x%2 | %3 (%4 Ch) | Lang: %5")
                .arg(a.logicalId)
                    .arg(a.streamId, 2, 16, QChar('0'))
                    .arg(a.codecName)
                    .arg(a.channels)
                    .arg(a.language);
            }

            for (const auto &s : chain.subtitleStreams) {
                qDebug().noquote() << QString("              |-- Sub   #%1: ID 0x%2 | Lang: %3")
                .arg(s.logicalId)
                    .arg(s.streamId, 2, 16, QChar('0'))
                    .arg(s.language);
            }

            int numChapters = chain.chapters.size();
            qDebug().noquote() << QString("              |-- Chapters (%1 Hauptkapitel):").arg(numChapters);

            for (const auto &ch : chain.chapters) {
                QString subInfo = ch.subChapters.isEmpty() ? "" : QString(" [mit %1 Sub-Chapters]").arg(ch.subChapters.size());
                qDebug().noquote() << QString("                    |-- Kapitel %1 | Start: %2 | Dauer: %3 | Menü: %4 (Idx %5) | Sektor: %6-%7%8")
                                          .arg(ch.number, 2, 10, QChar('0'))
                                          .arg(ch.startTime)
                                          .arg(ch.duration)
                                          .arg(ch.isMenuTarget ? "JA" : "NEIN")
                                          .arg(ch.menuOrderIndex)
                                          .arg(ch.startSector)
                                          .arg(ch.lastSector)
                                          .arg(subInfo);

                for (const auto &sub : ch.subChapters) {
                    qDebug().noquote() << QString("                          +-- Sub-Kapitel %1-%2 | Start: %3 | Dauer: %4 | Sektor: %5-%6")
                    .arg(ch.number)
                        .arg(sub.number)
                        .arg(sub.startTime)
                        .arg(sub.duration)
                        .arg(sub.startSector)
                        .arg(sub.lastSector);
                }
            }

            QStringList angleNums;
            for (const auto &ang : chain.angles) {
                angleNums << QString::number(ang.number);
            }
            qDebug().noquote() << QString("              +-- Angles (%1): [%2]")
                                      .arg(chain.angles.size())
                                      .arg(angleNums.join(", "));
        }
    }
    qDebug().noquote() << "==================================================";
}