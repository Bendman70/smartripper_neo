#include "RipManager.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QtConcurrent>
#include <QThread>
#include <QTime>

#include "DriveManager.h"
#include "DvdReader.h"
#include "DvdAnalyzer.h"
#include "SettingsManager.h"
#include "MediaStreamData.h"

extern "C" {
#include <dvdread/dvd_reader.h>
}

namespace {
QString formatDuration(qint64 totalSeconds)
{
    if (totalSeconds < 0) {
        totalSeconds = 0;
    }
    QTime time(0, 0);
    time = time.addSecs(totalSeconds);
    return time.toString("mm:ss");
}
}

RipManager::RipManager(DriveManager *driveManager, QObject *parent)
    : QObject(parent), m_driveManager(driveManager)
{
    if (!m_driveManager) {
        qWarning() << "[RipManager] Warnung: Kein gültiger DriveManager übergeben!";
    }
}

RipManager::~RipManager() {
    m_destroying = true;
    stopAndWait();
}

RipStartSnapshot RipManager::buildSnapshot(const DvdDiscNode &discTree,
                                           int discIndex,
                                           int seriesType,
                                           const QList<DvdAnalyzer::MainFeature> &targetFeatures,
                                           const QString &devicePath,
                                           double storedDriveSpeed)
{
    RipStartSnapshot snapshot;
    snapshot.discTree = discTree;
    snapshot.discIndex = discIndex > 0 ? discIndex : 1;
    snapshot.seriesType = seriesType;
    snapshot.targetFeatures = targetFeatures;
    snapshot.devicePath = devicePath;
    snapshot.storedDriveSpeed = storedDriveSpeed;
    return snapshot;
}

bool RipManager::isFileOutcomeSuccessful(const FileOutcome &outcome, QString *errorMessage)
{
    auto fail = [errorMessage](const QString &message) {
        if (errorMessage) {
            *errorMessage = message;
        }
        return false;
    };

    if (outcome.cancelled) {
        return fail(QStringLiteral("Rip abgebrochen"));
    }
    if (!outcome.opened) {
        return fail(QStringLiteral("Zieldatei konnte nicht geoeffnet werden"));
    }
    if (outcome.expectedBytes == 0) {
        return fail(QStringLiteral("Leere Ausgabe ohne erwartete Daten"));
    }
    if (!outcome.readSucceeded) {
        return fail(QStringLiteral("DVD-Lesefehler"));
    }
    if (!outcome.writeSucceeded) {
        return fail(QStringLiteral("Dateischreibfehler"));
    }
    if (!outcome.closed) {
        return fail(QStringLiteral("Zieldatei konnte nicht fehlerfrei geschlossen werden"));
    }
    if (outcome.writtenBytes != outcome.expectedBytes) {
        return fail(QStringLiteral("Unvollstaendige Ausgabe: %1 von %2 Bytes")
                        .arg(outcome.writtenBytes)
                        .arg(outcome.expectedBytes));
    }
    return true;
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

QList<RipManager::WorkItem> RipManager::buildWorkItems(const RipStartSnapshot &snapshot, QStringList *errors) const
{
    QList<WorkItem> workItems;
    const DvdDiscNode &discTree = snapshot.discTree;

    for (const DvdAnalyzer::MainFeature &feature : snapshot.targetFeatures) {
        if (feature.vtsNumber <= 0) {
            if (errors) {
                errors->append(QStringLiteral("Rip-Ziel ohne gueltige native VTS-Nummer"));
            }
            continue;
        }

        int titleIndex = -1;
        for (int i = 0; i < discTree.titles.size(); ++i) {
            if (discTree.titles.at(i).vtsNumber == feature.vtsNumber) {
                titleIndex = i;
                break;
            }
        }

        if (titleIndex < 0) {
            if (errors) {
                errors->append(QStringLiteral("VTS %1 nicht im Snapshot gefunden").arg(feature.vtsNumber));
            }
            continue;
        }

        const DvdTitleNode &titleNode = discTree.titles.at(titleIndex);
        int chainIndex = -1;
        for (int c = 0; c < titleNode.chains.size(); ++c) {
            if (titleNode.chains.at(c).number == feature.pgcNumber) {
                chainIndex = c;
                break;
            }
        }

        if (chainIndex < 0) {
            if (errors) {
                errors->append(QStringLiteral("PGC %1 in VTS %2 nicht gefunden")
                                   .arg(feature.pgcNumber)
                                   .arg(feature.vtsNumber));
            }
            continue;
        }

        const DvdChainNode &chain = titleNode.chains.at(chainIndex);
        if (chain.hasInvalidSectorRanges) {
            if (errors) {
                errors->append(QStringLiteral("PGC %1 in VTS %2 enthaelt ungueltige Sektorintervalle")
                                   .arg(feature.pgcNumber)
                                   .arg(feature.vtsNumber));
            }
            continue;
        }

        if (chain.angles.isEmpty()) {
            if (errors) {
                errors->append(QStringLiteral("PGC %1 in VTS %2 enthaelt keine Angles")
                                   .arg(feature.pgcNumber)
                                   .arg(feature.vtsNumber));
            }
            continue;
        }

        WorkItem item;
        item.titleIndex = titleIndex;
        item.chainIndex = chainIndex;
        item.vtsNumber = titleNode.vtsNumber;
        item.titleNumber = titleNode.number;
        item.chainNumber = chain.number;
        item.angleNumber = feature.angleNumber > 0 ? feature.angleNumber : 1;
        item.ranges = DvdNative::validatedRanges(chain.angles.first().cellSectors);
        item.totalBytes = DvdNative::totalSectorCount(item.ranges) * DvdNative::SectorSize;

        if (item.ranges.isEmpty() || item.totalBytes == 0) {
            if (errors) {
                errors->append(QStringLiteral("PGC %1 in VTS %2 enthaelt keine lesbaren Sektoren")
                                   .arg(feature.pgcNumber)
                                   .arg(feature.vtsNumber));
            }
            continue;
        }

        workItems.append(item);
    }

    return workItems;
}

void RipManager::applyProgressSnapshot(const ProgressSnapshot &snapshot)
{
    m_bytesRead = snapshot.bytesRead;
    m_bytesTotal = snapshot.bytesTotal;
    m_bytesPerSecond = snapshot.bytesPerSecond;
    m_inputBytes = snapshot.inputBytes;
    m_outputBytes = snapshot.outputBytes;
    m_elapsedTimeStr = snapshot.elapsedTimeStr;
    m_remainingTimeStr = snapshot.remainingTimeStr;
    m_speedKbS = snapshot.speedKbS;
    m_dvdSpeedMultiplier = snapshot.dvdSpeedMultiplier;

    if (snapshot.appendFile) {
        m_writtenFiles.append(snapshot.fileEntry);
        emit writtenFilesModelChanged();
    } else if (snapshot.updateFile && snapshot.fileIndex >= 0 && snapshot.fileIndex < m_writtenFiles.size()) {
        m_writtenFiles[snapshot.fileIndex] = snapshot.fileEntry;
        emit writtenFilesModelChanged();
    }

    emit progressChanged();
    emit statsChanged();
}

void RipManager::startRip(const QString &sourcePath, const QString &targetPath, const QString &dvdName) {
    if (m_state != State::Idle || m_ripFuture.isRunning()) {
        stopAndWait();
    }

    DvdDiscNode discTree;
    int discIndex = 1;
    int seriesType = 0;
    QList<DvdAnalyzer::MainFeature> targetFeatures;
    QString devicePath;

    if (m_driveManager) {
        discTree = m_driveManager->snapshotDiscTree();
        discIndex = m_driveManager->discIndex();
        if (discIndex <= 0) discIndex = 1;
        seriesType = m_driveManager->seriesType();
        targetFeatures = m_driveManager->targetFeatures();
        devicePath = m_driveManager->getPhysicalDrivePath();
    }

    if (targetFeatures.isEmpty() && !discTree.titles.isEmpty()) {
        if (seriesType == 1) {
            targetFeatures = DvdAnalyzer::findAllSeriesEpisodes(discTree);
            qDebug() << qPrintable(tr("[RipManager] Betriebsmodus: SERIE (Typ 1). Rippe %1 Episoden.").arg(targetFeatures.size()));
        } else {
            targetFeatures.append(DvdAnalyzer::findBestMainFeature(discTree));
            qDebug() << qPrintable(tr("[RipManager] Betriebsmodus: MOVIE oder TYP-2-SERIE. Rippe Hauptfeature als Ganzes."));
        }
    }

    double storedDriveSpeed = 0.0;
    if (!devicePath.isEmpty()) {
        const QVariant stored = SettingsManager::instance()->getSetting("gen", "drive_speed_" + devicePath);
        storedDriveSpeed = stored.isValid() ? stored.toDouble() : 0.0;
    }

    RipStartSnapshot snapshot = buildSnapshot(discTree, discIndex, seriesType, targetFeatures,
                                              devicePath, storedDriveSpeed);
    snapshot.sourcePath = sourcePath;
    snapshot.targetPath = targetPath;
    snapshot.dvdName = dvdName;

    startRipWithSnapshot(snapshot);
}

void RipManager::startRipWithSnapshot(const RipStartSnapshot &snapshot) {
    if (m_state != State::Idle || m_ripFuture.isRunning()) {
        stopAndWait();
    }

    ++m_generation;
    const quint64 generation = m_generation;

    qDebug() << "[RipManager] Starte präzisen Sektor-Rip von" << snapshot.sourcePath
             << "nach" << snapshot.targetPath << "(Medium:" << snapshot.dvdName << ")";

    QDir().mkpath(snapshot.targetPath);

    QStringList workErrors;
    const QList<WorkItem> workItems = buildWorkItems(snapshot, &workErrors);

    if (!workErrors.isEmpty() || workItems.isEmpty()) {
        const QString message = workErrors.isEmpty()
                ? tr("Keine gültigen Rip-Ziele gefunden.")
                : workErrors.join(QStringLiteral("; "));
        qWarning() << "[RipManager]" << message;

        m_state = State::Idle;
        m_isRipping = false;
        m_bytesRead = 0;
        m_bytesTotal = 0;
        emit isRippingChanged();
        emit progressChanged();
        emit threadDiscErrorOccurred(message);
        emit ripFinished(false, message);
        return;
    }

    m_cancelRequested = false;
    m_inputBytes = 0;
    m_outputBytes = 0;
    quint64 totalBytesAllFiles = 0;
    for (const WorkItem &item : workItems) {
        totalBytesAllFiles += item.totalBytes;
    }

    m_bytesRead = 0;
    m_bytesTotal = static_cast<qint64>(totalBytesAllFiles);
    m_bytesPerSecond = 0.0;
    m_speedKbS = 0.0;
    m_dvdSpeedMultiplier = 0.0;
    m_elapsedTimeStr = "00:00";
    m_remainingTimeStr = "--:--";

    m_writtenFiles.clear();
    emit writtenFilesModelChanged();

    m_state = State::Running;
    m_isRipping = true;
    emit isRippingChanged();
    emit statsChanged();
    emit progressChanged();

    m_sessionTimer.start();
    m_timer.start();

    m_ripFuture = QtConcurrent::run([this, snapshot, workItems, generation, totalBytesAllFiles]() {
        bool overallSuccess = true;
        bool cancelled = false;
        QString message;
        QStringList discErrors;
        QStringList fatalErrors;
        CompletionResult completion;
        completion.discTree = snapshot.discTree;
        completion.discIndex = snapshot.discIndex;

        quint64 cumulativeBytes = 0;

        dvd_reader_t *dvd = nullptr;
        if (snapshot.sourcePath.isEmpty() || !QFileInfo::exists(snapshot.sourcePath)) {
            overallSuccess = false;
            discErrors.append(tr("DVD-Quelle %1 ist nicht verfügbar.").arg(snapshot.sourcePath));
        } else {
            dvd = DVDOpen(snapshot.sourcePath.toLocal8Bit().constData());
        }

        if (!dvd && discErrors.isEmpty()) {
            overallSuccess = false;
            discErrors.append(tr("DVD konnte unter %1 nicht geöffnet werden.").arg(snapshot.sourcePath));
        }

        if (dvd) {
            for (int workIndex = 0; workIndex < workItems.size(); ++workIndex) {
                if (m_cancelRequested.load()) {
                    cancelled = true;
                    break;
                }

                const WorkItem &work = workItems.at(workIndex);

                QVariantMap fileEntry;
                fileEntry["fileName"] = QString("Title%1_Chain%2_Angle%3.ts")
                                            .arg(work.titleNumber, 2, 10, QChar('0'))
                                            .arg(work.chainNumber, 3, 10, QChar('0'))
                                            .arg(work.angleNumber, 2, 10, QChar('0'));
                fileEntry["currentBytes"] = qint64(0);
                fileEntry["totalBytes"] = work.totalBytes;
                fileEntry["progress"] = 0.0;

                ProgressSnapshot appendSnapshot;
                appendSnapshot.bytesRead = static_cast<qint64>(cumulativeBytes);
                appendSnapshot.bytesTotal = static_cast<qint64>(totalBytesAllFiles);
                appendSnapshot.appendFile = true;
                appendSnapshot.fileIndex = workIndex;
                appendSnapshot.fileEntry = fileEntry;
                QMetaObject::invokeMethod(this, [this, appendSnapshot, generation]() {
                    if (generation != m_generation) return;
                    applyProgressSnapshot(appendSnapshot);
                }, Qt::QueuedConnection);

                const QString tsFileName = fileEntry["fileName"].toString();
                const QString targetFilePath = snapshot.targetPath + "/" + tsFileName;

                dvd_file_t *vobFile = DVDOpenFile(dvd, work.vtsNumber, DVD_READ_TITLE_VOBS);
                if (!vobFile) {
                    overallSuccess = false;
                    discErrors.append(tr("VTS %1 (PGC %2) konnte nicht geöffnet werden.")
                                          .arg(work.vtsNumber)
                                          .arg(work.chainNumber));
                    break;
                }

                QFile destFile(targetFilePath);
                FileOutcome outcome;
                outcome.expectedBytes = work.totalBytes;

                if (!destFile.open(QIODevice::WriteOnly)) {
                    overallSuccess = false;
                    fatalErrors.append(tr("Zieldatei %1 konnte nicht geöffnet werden: %2")
                                           .arg(targetFilePath, destFile.errorString()));
                    DVDCloseFile(vobFile);
                    break;
                }
                outcome.opened = true;

                bool writeFailed = false;
                quint64 bytesWrittenThisFile = 0;
                qint64 intervalBytes = 0;

                auto readCallback = [&vobFile](quint32 firstSector, int blockCount, unsigned char *buffer) -> qint64 {
                    const ssize_t blocksRead = DVDReadBlocks(vobFile,
                                                             static_cast<int>(firstSector),
                                                             static_cast<size_t>(blockCount),
                                                             buffer);
                    return static_cast<qint64>(blocksRead);
                };

                auto writeCallback = [&destFile, &writeFailed](const unsigned char *data, qint64 size) -> bool {
                    const qint64 written = destFile.write(reinterpret_cast<const char *>(data), size);
                    if (written != size) {
                        writeFailed = true;
                        return false;
                    }
                    return true;
                };

                auto progressCallback = [&](quint64 bytesJustWritten) {
                    bytesWrittenThisFile += bytesJustWritten;
                    cumulativeBytes += bytesJustWritten;
                    intervalBytes += static_cast<qint64>(bytesJustWritten);

                    if (m_timer.elapsed() >= 250) {
                        const qint64 elapsedMs = m_timer.restart();
                        const double seconds = elapsedMs / 1000.0;

                        ProgressSnapshot progress;
                        progress.bytesRead = static_cast<qint64>(cumulativeBytes);
                        progress.bytesTotal = static_cast<qint64>(totalBytesAllFiles);
                        progress.inputBytes = cumulativeBytes;
                        progress.outputBytes = cumulativeBytes;
                        progress.bytesPerSecond = seconds > 0
                                ? (static_cast<double>(intervalBytes) / seconds)
                                : 0.0;
                        progress.speedKbS = progress.bytesPerSecond / 1024.0;
                        progress.dvdSpeedMultiplier = progress.speedKbS / 1385.0;

                        const qint64 totalElapsedSec = m_sessionTimer.elapsed() / 1000;
                        progress.elapsedTimeStr = formatDuration(totalElapsedSec);

                        if (cumulativeBytes > 0 && totalElapsedSec > 0) {
                            const double bytesPerSecOverall = static_cast<double>(cumulativeBytes) / totalElapsedSec;
                            const quint64 bytesRemaining = totalBytesAllFiles > cumulativeBytes
                                    ? totalBytesAllFiles - cumulativeBytes
                                    : 0;
                            const quint64 remainingSec = bytesPerSecOverall > 0
                                    ? static_cast<quint64>(bytesRemaining / bytesPerSecOverall)
                                    : 0;
                            progress.remainingTimeStr = formatDuration(remainingSec);
                        } else {
                            progress.remainingTimeStr = "--:--";
                        }

                        progress.updateFile = true;
                        progress.fileIndex = workIndex;
                        progress.fileEntry = fileEntry;
                        progress.fileEntry["currentBytes"] = static_cast<qint64>(bytesWrittenThisFile);
                        progress.fileEntry["totalBytes"] = work.totalBytes;
                        progress.fileEntry["progress"] = qMin(1.0, static_cast<double>(bytesWrittenThisFile) / work.totalBytes);

                        intervalBytes = 0;

                        QMetaObject::invokeMethod(this, [this, progress, generation]() {
                            if (generation != m_generation) return;
                            applyProgressSnapshot(progress);
                        }, Qt::QueuedConnection);
                    }
                };

                const DvdNative::ReadResult readResult = DvdNative::readSectorRanges(
                    work.ranges, readCallback, writeCallback, &m_cancelRequested, progressCallback);

                outcome.readSucceeded = readResult.success;
                outcome.writeSucceeded = !writeFailed;
                outcome.writtenBytes = readResult.bytesWritten;
                outcome.cancelled = readResult.cancelled || m_cancelRequested.load();

                const bool flushOk = destFile.flush();
                const bool noErrorBeforeClose = (destFile.error() == QFileDevice::NoError);
                destFile.close();
                outcome.closed = flushOk && noErrorBeforeClose && (destFile.error() == QFileDevice::NoError);

                DVDCloseFile(vobFile);

                QString fileError;
                const bool fileOk = isFileOutcomeSuccessful(outcome, &fileError);

                if (!fileOk) {
                    overallSuccess = false;
                    if (outcome.cancelled) {
                        cancelled = true;
                    } else {
                        if (!outcome.readSucceeded && outcome.writeSucceeded) {
                            discErrors.append(tr("Lesefehler in VTS %1 (PGC %2): %3")
                                                  .arg(work.vtsNumber)
                                                  .arg(work.chainNumber)
                                                  .arg(fileError));
                        } else {
                            fatalErrors.append(tr("Ausgabefehler %1: %2")
                                                   .arg(targetFilePath, fileError));
                        }
                    }
                    QFile::remove(targetFilePath);
                    break;
                }

                completion.discTree.titles[work.titleIndex].chains[work.chainIndex].exportedToTs = true;
                completion.discTree.titles[work.titleIndex].chains[work.chainIndex].exportPath = targetFilePath;
            }

            DVDClose(dvd);
        }

        const double elapsedSeconds = m_sessionTimer.elapsed() / 1000.0;
        completion.bytesRead = cumulativeBytes;
        const double totalMegaBytes = static_cast<double>(completion.bytesRead) / (1024.0 * 1024.0);
        const double speedMBps = elapsedSeconds > 0.0 ? totalMegaBytes / elapsedSeconds : 0.0;

        completion.cancelled = cancelled || m_cancelRequested.load();
        completion.success = overallSuccess && !completion.cancelled && discErrors.isEmpty() && fatalErrors.isEmpty();
        completion.discErrors = discErrors;
        completion.fatalErrors = fatalErrors;

        if (completion.cancelled) {
            completion.message = tr("Rip abgebrochen.");
        } else if (completion.success) {
            completion.message = tr("Rip erfolgreich abgeschlossen.");
        } else if (!fatalErrors.isEmpty()) {
            completion.message = fatalErrors.first();
        } else if (!discErrors.isEmpty()) {
            completion.message = discErrors.first();
        } else {
            completion.message = tr("Fehler beim Export.");
        }

        ProgressSnapshot finalProgress;
        finalProgress.bytesRead = static_cast<qint64>(completion.bytesRead);
        finalProgress.bytesTotal = static_cast<qint64>(totalBytesAllFiles);
        finalProgress.inputBytes = completion.bytesRead;
        finalProgress.outputBytes = completion.bytesRead;
        finalProgress.bytesPerSecond = elapsedSeconds > 0.0
                ? static_cast<double>(completion.bytesRead) / elapsedSeconds
                : 0.0;
        finalProgress.speedKbS = finalProgress.bytesPerSecond / 1024.0;
        finalProgress.dvdSpeedMultiplier = finalProgress.speedKbS / 1385.0;
        finalProgress.elapsedTimeStr = formatDuration(static_cast<qint64>(elapsedSeconds));
        if (completion.bytesRead > 0 && elapsedSeconds > 0.0) {
            finalProgress.remainingTimeStr = formatDuration(0);
        } else {
            finalProgress.remainingTimeStr = "--:--";
        }

        QMetaObject::invokeMethod(this, [this, finalProgress, generation]() {
            if (generation != m_generation) return;
            applyProgressSnapshot(finalProgress);
        }, Qt::QueuedConnection);

        if (!snapshot.devicePath.isEmpty() && speedMBps > snapshot.storedDriveSpeed && speedMBps > 0.0) {
            const QString settingKey = "drive_speed_" + snapshot.devicePath;
            const QString description = QString("Drive Speed %1").arg(snapshot.devicePath);
            const QString speedValue = QString::number(speedMBps);
            QMetaObject::invokeMethod(this, [this, settingKey, description, speedValue, generation]() {
                if (generation != m_generation) return;
                SettingsManager::instance()->saveSetting(settingKey, speedValue, "gen", description, "", "double");
            }, Qt::QueuedConnection);
        }

        QMetaObject::invokeMethod(this, [this, completion, generation]() {
            if (generation != m_generation) return;

            for (const QString &error : completion.discErrors) {
                emit threadDiscErrorOccurred(error);
            }
            for (const QString &error : completion.fatalErrors) {
                emit threadFatalErrorOccurred(error);
            }

            if (completion.success) {
                emit ripCompletedWithTree(true, completion.discTree, completion.discIndex);
            }

            m_isRipping = false;
            m_state = State::Idle;
            emit isRippingChanged();
            emit progressChanged();
            emit statsChanged();
            emit ripFinished(completion.success, completion.message);
        }, Qt::QueuedConnection);
    });
}

void RipManager::cancelRip() {
    if (m_state == State::Idle && !m_ripFuture.isRunning()) return;
    qDebug() << "[RipManager] Abbruch angefordert...";
    m_cancelRequested = true;
    if (m_state == State::Running) {
        m_state = State::Stopping;
    }
}

void RipManager::stopAndWait() {
    const bool wasActive = (m_state != State::Idle) || m_ripFuture.isRunning();
    if (!wasActive) {
        return;
    }

    m_cancelRequested = true;
    if (m_state == State::Running) {
        m_state = State::Stopping;
    }

    if (m_ripFuture.isRunning()) {
        m_ripFuture.waitForFinished();
    }

    ++m_generation;

    const bool wasRipping = m_isRipping;
    m_isRipping = false;
    m_state = State::Idle;

    if (!m_destroying) {
        if (wasRipping) {
            emit isRippingChanged();
        }
        emit progressChanged();
        emit statsChanged();
    }
}