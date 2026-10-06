#include "RipManager.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QtConcurrent>
#include <QThread>

#include "DvdReader.h"

extern "C" {
#include <dvdread/dvd_reader.h>
}

RipManager::RipManager(QObject *parent) : QObject(parent) {}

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

    qDebug() << "[RipManager] Starte präzisen Sektor-Rip von" << sourcePath << "nach" << targetPath;

    QDir().mkpath(targetPath);

    m_isRipping = true;
    m_cancelRequested = false;

    // Statistiken zurücksetzen
    m_inputBytes = 0;
    m_outputBytes = 0;
    m_bytesRead = 0;
    m_bytesTotal = 100; // Vorläufiger Startwert
    m_speedKbS = 0.0;
    m_dvdSpeedMultiplier = 0.0;
    m_elapsedTimeStr = "00:00";
    m_remainingTimeStr = "--:--";

    m_writtenFiles.clear();
    emit writtenFilesModelChanged();
    emit statsChanged();

    m_isRipping = true;
    emit isRippingChanged();
    emit progressChanged();

    m_sessionTimer.start();
    m_timer.start(); // Für Geschwindigkeits-Intervalle

    m_ripFuture = QtConcurrent::run([this, sourcePath, targetPath]() {
        bool overallSuccess = true;

        dvd_reader_t *dvd = DVDOpen(sourcePath.toLocal8Bit().constData());
        if (!dvd) {
            qWarning() << "[RipManager] DVD konnte nicht geöffnet werden.";
            overallSuccess = false;
        } else {
            auto titles = DvdReader::instance().getParsedTitles();

            if (titles.isEmpty()) {
                overallSuccess = false;
            } else {
                const auto &mainTitle = titles.first();
                const auto &pgcs = mainTitle.pgcs;

                int playAllPgcIndex = -1;
                auto parseDurationToSeconds = [](const QString &durationStr) -> int {
                    QStringList parts = durationStr.split(':');
                    if (parts.size() == 3) {
                        return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
                    }
                    return 0;
                };

                if (pgcs.size() >= 3) {
                    int longestPgcIdx = 0;
                    int maxDurationSec = 0;
                    int sumOtherDurationsSec = 0;
                    for (int i = 0; i < pgcs.size(); ++i) {
                        if (!pgcs.at(i).angles.isEmpty()) {
                            int durSec = parseDurationToSeconds(pgcs.at(i).angles.first().duration);
                            if (durSec > maxDurationSec) { maxDurationSec = durSec; longestPgcIdx = i; }
                        }
                    }
                    for (int i = 0; i < pgcs.size(); ++i) {
                        if (i != longestPgcIdx && !pgcs.at(i).angles.isEmpty()) {
                            sumOtherDurationsSec += parseDurationToSeconds(pgcs.at(i).angles.first().duration);
                        }
                    }
                    if (sumOtherDurationsSec > 0 && qAbs(maxDurationSec - sumOtherDurationsSec) < (sumOtherDurationsSec * 0.15)) {
                        playAllPgcIndex = longestPgcIdx;
                    }
                }

                QList<int> pgcIndicesToRip;
                quint64 totalSectorsAllFiles = 0;

                for (int i = 0; i < pgcs.size(); ++i) {
                    if (i == playAllPgcIndex) continue;
                    pgcIndicesToRip.append(i);
                    const auto &targetPgc = pgcs.at(i);
                    if (!targetPgc.angles.isEmpty()) {
                        for (const auto &cellRange : targetPgc.angles.first().cellSectors) {
                            if (cellRange.firstSector != 0 || cellRange.lastSector != 0) {
                                totalSectorsAllFiles += (cellRange.lastSector - cellRange.firstSector + 1);
                            }
                        }
                    }
                }

                int totalTargetCount = pgcIndicesToRip.size();
                if (totalTargetCount == 0 || totalSectorsAllFiles == 0) {
                    overallSuccess = false;
                } else {
                    // Gesamtes Ziel in Sektoren für den Gesamtfortschritt setzen
                    QMetaObject::invokeMethod(this, [this, totalSectorsAllFiles]() {
                        m_bytesTotal = totalSectorsAllFiles * 2048;
                    }, Qt::QueuedConnection);

                    dvd_file_t *vobFile = DVDOpenFile(dvd, mainTitle.titleNumber, DVD_READ_TITLE_VOBS);
                    if (!vobFile) {
                        overallSuccess = false;
                    } else {
                        quint64 cumulativeBytesRead = 0;
                        qint64 intervalBytesRead = 0;

                        for (int idx = 0; idx < pgcIndicesToRip.size() && !m_cancelRequested; ++idx) {
                            int pIdx = pgcIndicesToRip.at(idx);
                            int titleNum = mainTitle.titleNumber;
                            int chainNum = pIdx + 1;
                            int angleNum = 1;

                            QString tsFileName = QString("Title%1_Chain%2_Angle%3.ts")
                                                     .arg(titleNum, 2, 10, QChar('0'))
                                                     .arg(chainNum, 3, 10, QChar('0'))
                                                     .arg(angleNum, 2, 10, QChar('0'));
                            QString targetFilePath = targetPath + "/" + tsFileName;

                            quint64 fileTotalBytes = 0;
                            const auto &targetPgc = pgcs.at(pIdx);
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

                            QFile destFile(targetFilePath);
                            if (!destFile.open(QIODevice::WriteOnly)) {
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

                                        // UI / Stats Live Update alle ~250ms oder blockweise
                                        if (m_timer.elapsed() >= 250) {
                                            qint64 elapsedMs = m_timer.restart();
                                            double seconds = elapsedMs / 1000.0;
                                            if (seconds > 0) {
                                                m_speedKbS = (static_cast<double>(intervalBytesRead) / 1024.0) / seconds;
                                                // 1x DVD Speed = 1385 KB/s
                                                m_dvdSpeedMultiplier = m_speedKbS / 1385.0;
                                            }
                                            intervalBytesRead = 0;

                                            // Gesamtzeit & Restzeit berechnen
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
                                    if (writeError) break;
                                }
                            }
                            destFile.close();
                            if (writeError) break;
                        }
                        DVDCloseFile(vobFile);
                    }
                }
            }
            DVDClose(dvd);
        }

        QMetaObject::invokeMethod(this, [this, overallSuccess]() {
            m_isRipping = false;
            emit isRippingChanged();
            emit ripFinished(overallSuccess, overallSuccess ? "Export erfolgreich." : "Fehler beim Export.");
        }, Qt::QueuedConnection);
    });
}

void RipManager::cancelRip() {
    if (!m_isRipping) return;
    qDebug() << "[RipManager] Abbruch angefordert...";
    m_cancelRequested = true;
}