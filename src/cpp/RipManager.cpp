#include "RipManager.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QtConcurrent>
#include <QThread>
#include <QTime>

#include "DriveManager.h"
#include "DvdReader.h"
#include "DvdAnalyzer.h"
#include "SettingsManager.h"
#include "MediaJobManager.h"
#include "MediaDisc.h"
#include "MediaJob.h"
#include "MediaStreamData.h"

extern "C" {
#include <dvdread/dvd_reader.h>
}

RipManager::RipManager(DriveManager *driveManager, QObject *parent)
    : QObject(parent), m_driveManager(driveManager)
{
    if (!m_driveManager) {
        qWarning() << "[RipManager] Warnung: Kein gültiger DriveManager übergeben!";
    }
}

RipManager::~RipManager() {
    // Erzwinge den Abbruch und warte maximal kurz, damit keine Threads verwaisen
    // oder im Futex hängen bleiben.
    cancelRip();
    if (m_ripFuture.isRunning()) {
        m_ripFuture.waitForFinished();
    }
}

bool RipManager::isRipping() const {
    return m_isRipping;
}

qint64 RipManager::bytesRead() const {
    return m_bytesRead;
}

qint64 RipManager::bytesTotal() const {
    return m_bytesTotal;
}

double RipManager::bytesPerSecond() const {
    return m_bytesPerSecond;
}

void RipManager::startRip(const QString &sourcePath, const QString &targetPath, const QString &dvdName) {
    if (m_isRipping) return;

    qDebug() << "[RipManager] Starte präzisen Sektor-Rip von" << sourcePath << "nach" << targetPath << "(Medium:" << dvdName << ")";

    QDir().mkpath(targetPath);

    m_isRipping = true;
    m_cancelRequested = false;

    m_inputBytes = 0;
    m_outputBytes = 0;
    m_bytesRead = 0;
    m_bytesTotal = 100;
    m_speedKbS = 0.0;
    m_dvdSpeedMultiplier = 0.0;
    m_elapsedTimeStr = "00:00";
    m_remainingTimeStr = "--:--";

    m_writtenFiles.clear();
    emit writtenFilesModelChanged();
    emit statsChanged();
    emit isRippingChanged();
    emit progressChanged();

    m_sessionTimer.start();
    m_timer.start();

    m_ripFuture = QtConcurrent::run([this, sourcePath, targetPath]() {
        bool overallSuccess = true;

        dvd_reader_t *dvd = DVDOpen(sourcePath.toLocal8Bit().constData());
        if (!dvd) {
            qWarning() << "[RipManager] DVD konnte unter" << sourcePath << "nicht geöffnet werden.";
            overallSuccess = false;
        } else {
            QVector<TitleItem> titles;
            QList<DvdAnalyzer::MainFeature> targetFeatures;

            if (m_driveManager && m_driveManager->dvdReader()) {
                titles = m_driveManager->dvdReader()->getParsedTitles();

                if (m_driveManager->seriesType() == 1) {
                    targetFeatures = m_driveManager->dvdAnalyzer()->findAllSeriesEpisodes(titles);
                    qDebug() << qPrintable(tr("[RipManager] Betriebsmodus: SERIE (Typ 1). Rippe %1 Episoden.").arg(targetFeatures.size()));
                } else {
                    targetFeatures.append(m_driveManager->dvdAnalyzer()->findBestMainFeature(titles));
                    qDebug() << qPrintable(tr("[RipManager] Betriebsmodus: MOVIE oder TYP-2-SERIE. Rippe Hauptfeature als Ganzes."));
                }
            }

            if (titles.isEmpty() || targetFeatures.isEmpty()) {
                qWarning() << "[RipManager] Keine gültigen Titel oder Rip-Ziele im DriveManager gefunden.";
                overallSuccess = false;
            } else {
                qDebug() << "[RipManager] Starte Rip mit" << targetFeatures.size() << "Ziel-Feature(s).";

                quint64 totalSectorsAllFiles = 0;
                QList<QPair<int, int>> pgcWorkList;

                // 1. SCHRITT: Zuerst ALLE Jobs dieser Disc standardmäßig auf exportedToTs = false setzen
                if (m_driveManager) {
                    auto &jobMgr = MediaJobManager::instance();
                    for (auto *disc : jobMgr.discs()) {
                        if (disc && disc->driveManager() == m_driveManager) {
                            auto jobs = disc->jobs();
                            for (auto &job : jobs) {
                                job.exportedToTs = false;
                            }
                            disc->setJobs(jobs);
                        }
                    }
                }

                // 2. SCHRITT: Ziel-Features durchgehen und pgcWorkList füllen
                for (const auto &feature : targetFeatures) {
                    int titleIdx = -1;
                    for (int i = 0; i < titles.size(); ++i) {
                        if (titles.at(i).titleNumber == feature.titleNumber) {
                            titleIdx = i;
                            break;
                        }
                    }

                    if (titleIdx != -1) {
                        const auto &titleItem = titles.at(titleIdx);
                        for (int p = 0; p < titleItem.pgcs.size(); ++p) {
                            if (titleItem.pgcs.at(p).pgcNumber == feature.pgcNumber) {
                                pgcWorkList.append({titleIdx, p});
                                break;
                            }
                        }
                    }
                }

                // 3. SCHRITT: Nur für die tatsächlich in der pgcWorkList gelandeten PGCs das Flag auf true setzen
                int discIdx = 1;
                if (m_driveManager && !pgcWorkList.isEmpty()) {
                    auto &jobMgr = MediaJobManager::instance();
                    for (auto *disc : jobMgr.discs()) {
                        if (disc && disc->driveManager() == m_driveManager) {
                            discIdx = disc->discIndex();
                            auto jobs = disc->jobs();

                            for (int w = 0; w < pgcWorkList.size(); ++w) {
                                int tIdx = pgcWorkList.at(w).first;
                                int pIdx = pgcWorkList.at(w).second;

                                int targetTitleNum = titles.at(tIdx).titleNumber;
                                int targetPgcNum = titles.at(tIdx).pgcs.at(pIdx).pgcNumber;

                                for (auto &job : jobs) {
                                    if (job.titleIndex == targetTitleNum && job.chainIndex == targetPgcNum) {
                                        job.exportedToTs = true;
                                    }
                                }
                            }
                            disc->setJobs(jobs);
                        }
                    }
                }

                // 3.5 SCHRITT: Autarke Episoden- und Kapitelanalyse via DvdAnalyzer ausführen und in den JobManager schieben
                if (m_driveManager && !pgcWorkList.isEmpty()) {
                    auto &jobMgr = MediaJobManager::instance();

                    for (int w = 0; w < pgcWorkList.size(); ++w) {
                        int tIdx = pgcWorkList.at(w).first;
                        int pIdx = pgcWorkList.at(w).second;

                        const auto &titleItem = titles.at(tIdx);
                        const auto &pgcItem = titleItem.pgcs.at(pIdx);

                        int tNum = titleItem.titleNumber;
                        int pNum = pgcItem.pgcNumber;

                        // Autarker Aufruf des DvdAnalyzers mit dem TitleItem
                        QList<Episode> pgcEps = DvdAnalyzer::analyzeEpisodesForPgc(discIdx, titleItem, pNum);

                        if (!pgcEps.isEmpty()) {
                            auto *epContainer = jobMgr.addEpisodes(discIdx);
                            epContainer->sourceTitleNumber = tNum;
                            epContainer->sourcePgcNumber = pNum;
                            epContainer->setEpisodes(pgcEps);
                        }
                    }
                }

                // 4. SCHRITT: Sektoren für die Dateigrößen / Fortschrittsberechnung summieren
                for (int w = 0; w < pgcWorkList.size(); ++w) {
                    const auto &targetPgc = titles.at(pgcWorkList.at(w).first).pgcs.at(pgcWorkList.at(w).second);
                    if (!targetPgc.angles.isEmpty()) {
                        for (const auto &cellRange : targetPgc.angles.first().cellSectors) {
                            if (cellRange.firstSector != 0 || cellRange.lastSector != 0) {
                                totalSectorsAllFiles += (cellRange.lastSector - cellRange.firstSector + 1);
                            }
                        }
                    }
                }

                if (pgcWorkList.isEmpty() || totalSectorsAllFiles == 0) {
                    overallSuccess = false;
                } else {
                    QMetaObject::invokeMethod(this, [this, totalSectorsAllFiles]() {
                        m_bytesTotal = totalSectorsAllFiles * 2048;
                    }, Qt::QueuedConnection);

                    quint64 cumulativeBytesRead = 0;
                    qint64 intervalBytesRead = 0;

                    for (int idx = 0; idx < pgcWorkList.size() && !m_cancelRequested; ++idx) {
                        int titleIdx = pgcWorkList.at(idx).first;
                        int pgcIdx = pgcWorkList.at(idx).second;

                        const auto &titleItem = titles.at(titleIdx);
                        const auto &targetPgc = titleItem.pgcs.at(pgcIdx);

                        int titleNum = titleItem.titleNumber;
                        int chainNum = targetPgc.pgcNumber;
                        int angleNum = 1;

                        QString tsFileName = QString("Title%1_Chain%2_Angle%3.ts")
                                                 .arg(titleNum, 2, 10, QChar('0'))
                                                 .arg(chainNum, 3, 10, QChar('0'))
                                                 .arg(angleNum, 2, 10, QChar('0'));
                        QString targetFilePath = targetPath + "/" + tsFileName;

                        quint64 fileTotalBytes = 0;
                        if (!targetPgc.angles.isEmpty()) {
                            for (const auto &cellRange : targetPgc.angles.first().cellSectors) {
                                if (cellRange.firstSector != 0 || cellRange.lastSector != 0) {
                                    fileTotalBytes += static_cast<quint64>(cellRange.lastSector - cellRange.firstSector + 1) * 2048;
                                }
                            }
                        }
                        if (fileTotalBytes == 0) fileTotalBytes = 1;

                        QVariantMap fileEntry;
                        fileEntry["fileName"] = tsFileName;
                        fileEntry["currentBytes"] = qint64(0);
                        fileEntry["totalBytes"] = fileTotalBytes;
                        fileEntry["progress"] = 0.0;

                        QMetaObject::invokeMethod(this, [this, fileEntry]() {
                            m_writtenFiles.append(fileEntry);
                            emit writtenFilesModelChanged();
                        }, Qt::QueuedConnection);

                        dvd_file_t *vobFile = DVDOpenFile(dvd, titleNum, DVD_READ_TITLE_VOBS);
                        if (!vobFile) {
                            overallSuccess = false;
                            break;
                        }

                        QFile destFile(targetFilePath);
                        if (!destFile.open(QIODevice::WriteOnly)) {
                            DVDCloseFile(vobFile);
                            overallSuccess = false;
                            break;
                        }

                        bool writeError = false;
                        quint64 bytesWrittenThisFile = 0;

                        if (!targetPgc.angles.isEmpty()) {
                            const auto &angle = targetPgc.angles.first();
                            for (const auto &cellRange : angle.cellSectors) {
                                if (m_cancelRequested) { break; }
                                quint32 sector = cellRange.firstSector;
                                quint32 lastSector = cellRange.lastSector;
                                if (sector == 0 && lastSector == 0) continue;

                                while (sector <= lastSector && !m_cancelRequested) {
                                    // Sofortiger Ausstieg bei Abbruchwunsch
                                    if (m_cancelRequested) break;

                                    int sectorsToRead = qMin(32, static_cast<int>(lastSector - sector + 1));
                                    char buffer[2048 * 32];
                                    int blocksRead = DVDReadBlocks(vobFile, static_cast<int>(sector), sectorsToRead, reinterpret_cast<unsigned char*>(buffer));

                                    if (blocksRead <= 0) {
                                        writeError = true;
                                        break;
                                    }

                                    int bytesReadNow = blocksRead * 2048;
                                    if (destFile.write(buffer, bytesReadNow) != bytesReadNow) {
                                        writeError = true;
                                        break;
                                    }

                                    sector += blocksRead;
                                    bytesWrittenThisFile += bytesReadNow;
                                    cumulativeBytesRead += bytesReadNow;
                                    intervalBytesRead += bytesReadNow;

                                    if (m_timer.elapsed() >= 250) {
                                        qint64 elapsedMs = m_timer.restart();
                                        double seconds = elapsedMs / 1000.0;
                                        if (seconds > 0) {
                                            m_speedKbS = (static_cast<double>(intervalBytesRead) / 1024.0) / seconds;
                                            m_dvdSpeedMultiplier = m_speedKbS / 1385.0;
                                        }
                                        intervalBytesRead = 0;

                                        qint64 totalElapsedSec = m_sessionTimer.elapsed() / 1000;
                                        QTime tElapsed(0, 0);
                                        tElapsed = tElapsed.addSecs(totalElapsedSec);
                                        m_elapsedTimeStr = tElapsed.toString("mm:ss");

                                        if (cumulativeBytesRead > 0 && totalElapsedSec > 0) {
                                            double bytesPerSecOverall = static_cast<double>(cumulativeBytesRead) / totalElapsedSec;
                                            quint64 bytesRemaining = (m_bytesTotal > cumulativeBytesRead) ? (m_bytesTotal - cumulativeBytesRead) : 0;
                                            quint64 remainingSec = static_cast<quint64>(bytesRemaining / bytesPerSecOverall);
                                            QTime tRemaining(0, 0);
                                            tRemaining = tRemaining.addSecs(remainingSec);
                                            m_remainingTimeStr = tRemaining.toString("mm:ss");
                                        }

                                        m_inputBytes = cumulativeBytesRead;
                                        m_outputBytes = cumulativeBytesRead;
                                        m_bytesRead = cumulativeBytesRead;

                                        QVariantMap updatedEntry;
                                        updatedEntry["fileName"] = tsFileName;
                                        updatedEntry["currentBytes"] = static_cast<qint64>(bytesWrittenThisFile);
                                        updatedEntry["totalBytes"] = fileTotalBytes;
                                        updatedEntry["progress"] = qMin(1.0, static_cast<double>(bytesWrittenThisFile) / fileTotalBytes);

                                        QMetaObject::invokeMethod(this, [this, updatedEntry]() {
                                            if (!m_writtenFiles.isEmpty()) {
                                                m_writtenFiles.last() = updatedEntry;
                                                emit writtenFilesModelChanged();
                                            }
                                            emit progressChanged();
                                            emit statsChanged();
                                        }, Qt::QueuedConnection);
                                    }
                                }
                                if (writeError || m_cancelRequested) break;
                            }
                        }
                        destFile.close();
                        DVDCloseFile(vobFile);
                        if (writeError || m_cancelRequested) break;
                    }
                }
            }
            DVDClose(dvd);
        }

        double elapsedSeconds = m_sessionTimer.elapsed() / 1000.0;
        double totalMegaBytes = static_cast<double>(m_bytesRead) / (1024.0 * 1024.0);
        double speedMBps = (elapsedSeconds > 0) ? (totalMegaBytes / elapsedSeconds) : 0.0;

        if (m_driveManager && speedMBps > 0.0) {
            QString devPath = m_driveManager->getPhysicalDrivePath();
            QString settingKey = "drive_speed_" + devPath;
            QString description = QString("Drive Speed %1").arg(devPath);

            QVariant existingVal = SettingsManager::instance()->getSetting("gen", settingKey);
            double storedSpeed = existingVal.isValid() ? existingVal.toDouble() : 0.0;

            if (speedMBps > storedSpeed) {
                SettingsManager::instance()->saveSetting(
                    settingKey,
                    QString::number(speedMBps),
                    "gen",
                    description,
                    "",
                    "double"
                    );
            }
        }

        QMetaObject::invokeMethod(this, [this, overallSuccess]() {
            m_isRipping = false;
            emit isRippingChanged();
            emit ripFinished(overallSuccess && !m_cancelRequested,
                             m_cancelRequested ? tr("Rip abgebrochen.") : (overallSuccess ? tr("Rip erfolgreich abgeschlossen.") : tr("Fehler beim Export.")));
        }, Qt::QueuedConnection);
    });
}

void RipManager::cancelRip() {
    if (!m_isRipping) return;
    qDebug() << "[RipManager] Abbruch angefordert...";
    m_cancelRequested = true;
}