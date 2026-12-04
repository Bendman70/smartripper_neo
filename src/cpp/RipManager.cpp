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
#include "MediaStreamData.h"
// Hinweis: MediaJobManager, MediaDisc, MediaJob werden hier nicht mehr direkt benötigt!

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
        DvdDiscNode discTree;
        int discIndex = 1;
        if (m_driveManager) {
            discIndex = m_driveManager->discIndex();
            if (discIndex <= 0) discIndex = 1;
        }

        QList<QPair<int, int>> chainWorkList; // Paar aus {titleIndex, chainIndex}

        dvd_reader_t *dvd = DVDOpen(sourcePath.toLocal8Bit().constData());
        if (!dvd) {
            qWarning() << "[RipManager] DVD konnte unter" << sourcePath << "nicht geöffnet werden.";
            overallSuccess = false;
        } else {
            QList<DvdAnalyzer::MainFeature> targetFeatures;

            if (m_driveManager && m_driveManager->dvdReader()) {
                discTree = m_driveManager->dvdReader()->getDiscTree();

                // Falls dein DriveManager eine Methode für den Disc-Index hat, hier zuweisen:
                // discIndex = m_driveManager->discIndex();

                bool isHardcore = discTree.isHardcore;
                if (isHardcore) {
                    qDebug() << "[RipManager] >>> HARDCORE-MODUS AKTIV: Verhalte mich wie ein DVD-Player <<<";
                }

                if (m_driveManager->seriesType() == 1) {
                    targetFeatures = DvdAnalyzer::findAllSeriesEpisodes(discTree);
                    qDebug() << qPrintable(tr("[RipManager] Betriebsmodus: SERIE (Typ 1). Rippe %1 Episoden.").arg(targetFeatures.size()));
                } else {
                    targetFeatures.append(DvdAnalyzer::findBestMainFeature(discTree));
                    qDebug() << qPrintable(tr("[RipManager] Betriebsmodus: MOVIE oder TYP-2-SERIE. Rippe Hauptfeature als Ganzes."));
                }
            }

            if (discTree.titles.isEmpty() || targetFeatures.isEmpty()) {
                qWarning() << "[RipManager] Keine gültigen Titel oder Rip-Ziele im DriveManager gefunden.";
                overallSuccess = false;
            } else {
                qDebug() << "[RipManager] Starte Rip mit" << targetFeatures.size() << "Ziel-Feature(s).";

                quint64 totalSectorsAllFiles = 0;

                // Ziel-Features durchgehen und chainWorkList über den neuen Baum füllen
                for (const auto &feature : targetFeatures) {
                    int titleIdx = -1;
                    for (int i = 0; i < discTree.titles.size(); ++i) {
                        if (discTree.titles.at(i).number == feature.titleNumber) {
                            titleIdx = i;
                            break;
                        }
                    }

                    if (titleIdx != -1) {
                        const auto &titleNode = discTree.titles.at(titleIdx);
                        for (int c = 0; c < titleNode.chains.size(); ++c) {
                            if (titleNode.chains.at(c).number == feature.pgcNumber) {
                                chainWorkList.append({titleIdx, c});
                                break;
                            }
                        }
                    }
                }

                // Sektoren über den neuen Baum (Angles / CellSectors) summieren
                for (int w = 0; w < chainWorkList.size(); ++w) {
                    const auto &targetChain = discTree.titles.at(chainWorkList.at(w).first).chains.at(chainWorkList.at(w).second);
                    if (!targetChain.angles.isEmpty()) {
                        for (const auto &cellRange : targetChain.angles.first().cellSectors) {
                            if (cellRange.firstSector != 0 || cellRange.lastSector != 0) {
                                totalSectorsAllFiles += (cellRange.lastSector - cellRange.firstSector + 1);
                            }
                        }
                    }
                }

                if (chainWorkList.isEmpty() || totalSectorsAllFiles == 0) {
                    overallSuccess = false;
                } else {
                    QMetaObject::invokeMethod(this, [this, totalSectorsAllFiles]() {
                        m_bytesTotal = totalSectorsAllFiles * 2048;
                    }, Qt::QueuedConnection);

                    quint64 cumulativeBytesRead = 0;
                    qint64 intervalBytesRead = 0;

                    for (int idx = 0; idx < chainWorkList.size() && !m_cancelRequested; ++idx) {
                        int titleIdx = chainWorkList.at(idx).first;
                        int chainIdx = chainWorkList.at(idx).second;

                        const auto &titleNode = discTree.titles.at(titleIdx);
                        const auto &targetChain = titleNode.chains.at(chainIdx);

                        int titleNum = titleNode.number;
                        int chainNum = targetChain.number;
                        int angleNum = 1;

                        QString tsFileName = QString("Title%1_Chain%2_Angle%3.ts")
                                                 .arg(titleNum, 2, 10, QChar('0'))
                                                 .arg(chainNum, 3, 10, QChar('0'))
                                                 .arg(angleNum, 2, 10, QChar('0'));
                        QString targetFilePath = targetPath + "/" + tsFileName;

                        quint64 fileTotalBytes = 0;
                        if (!targetChain.angles.isEmpty()) {
                            for (const auto &cellRange : targetChain.angles.first().cellSectors) {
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

                        // Ausleselogik via DVDReadBlocks
                        if (!targetChain.angles.isEmpty()) {
                            const auto &angle = targetChain.angles.first();
                            for (const auto &cellRange : angle.cellSectors) {
                                if (m_cancelRequested) { break; }
                                quint32 sector = cellRange.firstSector;
                                quint32 lastSector = cellRange.lastSector;
                                if (sector == 0 && lastSector == 0) continue;

                                while (sector <= lastSector && !m_cancelRequested) {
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

                        for (const auto &workPair : chainWorkList) {
                            if (workPair.first == titleIdx && workPair.second == chainIdx) {
                                discTree.titles[titleIdx].chains[chainIdx].exportedToTs = true;
                                discTree.titles[titleIdx].chains[chainIdx].exportPath = targetFilePath;
                            }
                        }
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

        // --- Export-Flag direkt im Baum für die erfolgreich gerippten Chains setzen ---
        for (const auto &workPair : chainWorkList) {
            int tIdx = workPair.first;
            int cIdx = workPair.second;
        }

        // --- Abschluss: Signal feuern, wenn der Rip erfolgreich war ---
        bool successFinal = overallSuccess && !m_cancelRequested;
        QMetaObject::invokeMethod(this, [this, successFinal, discTree, discIndex]() {
            m_isRipping = false;
            emit isRippingChanged();
            emit ripFinished(successFinal,
                             m_cancelRequested ? tr("Rip abgebrochen.") : (successFinal ? tr("Rip erfolgreich abgeschlossen.") : tr("Fehler beim Export.")));

            if (successFinal) {
                emit ripCompletedWithTree(true, discTree, discIndex);
            }
        }, Qt::QueuedConnection);
    });
}

void RipManager::cancelRip() {
    if (!m_isRipping) return;
    qDebug() << "[RipManager] Abbruch angefordert...";
    m_cancelRequested = true;
}