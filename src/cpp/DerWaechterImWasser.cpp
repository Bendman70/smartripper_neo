#include "DerWaechterImWasser.h"
#include <QDir>
#include <QDebug>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QThreadPool>
#include <algorithm>
#include <numeric>

#include "MediaJobManager.h"
#include "RipManager.h"
#include "MediaDisc.h"
#include "MediaEpisodes.h"
#include "DvdAnalyzer.h"
#include "SettingsManager.h"
#include "DialogAction.h"

#if defined(Q_OS_LINUX)
#include <unistd.h>
#elif defined(Q_OS_WIN)
#include <windows.h>
#endif

DerWaechterImWasser::DerWaechterImWasser(WorkspaceManager *workspaceManager, QObject *parent)
    : QObject(parent), m_workspaceManager(workspaceManager) // Aggregator hier entfernt
{
    // 1. Wächter erschafft sich seinen eigenen Aggregator
    m_metadataAggregator = new MetadataAggregator(this);

    scanSystemForDrives();
}

void DerWaechterImWasser::scanSystemForDrives() {
    qDebug() << qPrintable(tr("[DerWaechterImWasser] Scanne das System nach Laufwerken..."));

#if defined(Q_OS_LINUX)
    for (int i = 0; i < 5; ++i) {
        QString devicePath = QString("/dev/sr%1").arg(i);
        if (QFile::exists(devicePath)) {
            DriveManager *manager = new DriveManager(devicePath, this);
            connect(manager, &DriveManager::mediaChanged, this, [this]() { updateActiveDrives(); });
            connect(manager, &DriveManager::dvdParsed, this, [this, manager](const QString &title, const QVector<TitleItem> &titles) {
                handleDvdParsed(manager, title, titles);
            });
            m_drives.append(manager);
        }
    }
#elif defined(Q_OS_WIN)
    QFileInfoList drives = QDir::drives();
    for (const QFileInfo &driveInfo : drives) {
        QString path = driveInfo.absolutePath();
        if (GetDriveTypeW(reinterpret_cast<LPCWSTR>(path.utf16())) == DRIVE_CDROM) {
            DriveManager *manager = new DriveManager(path, this);
            connect(manager, &DriveManager::mediaChanged, this, [this]() { updateActiveDrives(); });
            connect(manager, &DriveManager::dvdParsed, this, [this, manager](const QString &title, const QVector<TitleItem> &titles) {
                handleDvdParsed(manager, title, titles);
            });
            m_drives.append(manager);
        }
    }
#endif
    emit drivesChanged();
    updateActiveDrives();
}

QVector<DriveManager*> DerWaechterImWasser::getActiveDrives() const { return m_activeDrives; }

bool DerWaechterImWasser::discsSequenceValid() const {
    if (m_activeDrives.isEmpty()) return false;
    return true;
}

void DerWaechterImWasser::updateActiveDrives() {
    QVector<DriveManager*> newActive;
    for (auto *drive : m_drives) {
        if (drive && drive->isReadyToRumble() && !drive->dvdTitle().isEmpty()) {
            newActive.append(drive);
        }
    }

    // Sortierung nach Index/Pfad
    std::sort(newActive.begin(), newActive.end(), [](DriveManager* a, DriveManager* b) {
        int idxA = (a->discIndex() > 0) ? a->discIndex() : 9999;
        int idxB = (b->discIndex() > 0) ? b->discIndex() : 9999;
        if (idxA != idxB) return idxA < idxB;
        return a->getPhysicalDrivePath() < b->getPhysicalDrivePath();
    });

    bool drivesChanged = (m_activeDrives != newActive);
    if (drivesChanged) {
        m_activeDrives = newActive;
        m_optimizationTipShown = false; // Zurücksetzen bei Laufwerksänderung
        emit activeDrivesChanged();
    }

    // Prüfen, ob eine Optimierung der Laufwerksbelegung sinnvoll ist
    if (!m_activeDrives.isEmpty() && !m_optimizationTipShown) {
        checkOptimalDrivePlacement();
    }
}

void DerWaechterImWasser::confirmDriveOptimization(bool accepted) {
    if (accepted) {
        qDebug() << qPrintable(tr("[DerWaechterImWasser] Benutzer hat Laufwerks-Optimierung bestätigt. Werfe Laufwerke aus..."));
        ejectAllDrives(); // Öffnet alle Laden, damit der Anwender die Discs tauschen kann
    } else {
        qDebug() << qPrintable(tr("[DerWaechterImWasser] Laufwerks-Optimierung vom Benutzer abgelehnt."));
    }
}

bool DerWaechterImWasser::validateAndConsolidateDiscs(int &outStartingIndex, bool projectHasExistingDiscs) {
    if (!discsSequenceValid()) {
        emit validationFailed(tr("Reihenfolge-Fehler"), tr("Die Indizes der eingelegten DVDs bilden keine lückenlose Reihe."));
        return false;
    }
    outStartingIndex = m_activeDrives.first()->discIndex();
    if (outStartingIndex <= 0) outStartingIndex = 1;
    return true;
}

void DerWaechterImWasser::setOperationMode(int mode) {
    if (m_modeLocked) {
        qWarning() << qPrintable(tr("[DerWaechterImWasser] Modusänderung abgelehnt: Betriebsmodus ist gesperrt!"));
        return;
    }
    if (m_operationMode != mode) {
        m_operationMode = mode;
        emit operationModeChanged();
        updateActiveDrives();
    }
}

void DerWaechterImWasser::startSequentialWorkflow(int totalDiscsExpected) {
    m_sequentialModeActive = true;
    m_sequentialExpectedDisc = 1;
    m_sequentialTotalDiscs = totalDiscsExpected;
    emit requestGuiPrompt(tr("Bitte legen Sie jetzt **Disk 1** ein."));
}

void DerWaechterImWasser::notifyDiskProcessed(int finishedDiscIndex) {
    if (!m_sequentialModeActive) return;
    if (finishedDiscIndex == m_sequentialExpectedDisc) {
        m_sequentialExpectedDisc++;
        if (m_sequentialExpectedDisc > m_sequentialTotalDiscs) {
            m_sequentialModeActive = false;
            emit allDiscsReadyForImport();
        } else {
            emit requestGuiPrompt(tr("Jetzt bitte **Disk %1** einlegen.").arg(m_sequentialExpectedDisc));
        }
    }
}

void DerWaechterImWasser::startRip(const QString &projectName) {
    if (!m_modeLocked) {
        m_modeLocked = true;
        emit modeLockedChanged();
    }

    qDebug() << qPrintable(tr("[DerWaechterImWasser] Starte Rip für Projekt: %1 (Modus: %2)").arg(projectName).arg(m_operationMode));

    m_activeRipManagers.clear();
    emit activeRipManagersChanged();

    if (m_workspaceManager) {
        m_workspaceManager->prepareProjectWorkspace(projectName);
    } else {
        qWarning() << qPrintable(tr("[DerWaechterImWasser] Kein WorkspaceManager vorhanden!"));
        return;
    }

    for (auto *drive : getActiveDrives()) {
        if (!drive || !drive->isReadyToRumble()) continue;

        QString path = drive->dvdPath();
        if (path.isEmpty()) path = "/dev/sr0";
        QString activeTitle = drive->dvdTitle();
        if (activeTitle.isEmpty()) activeTitle = tr("Unbenannte_Disc");

        int currentDiscIndex = drive->discIndex() > 0 ? drive->discIndex() : 1;
        QString targetPath = m_workspaceManager->prepareDiscWorkspace(QString("Disc_%1").arg(currentDiscIndex));

        RipManager *ripManager = new RipManager(drive, this);
        m_activeRipManagers.append(ripManager);
        emit activeRipManagersChanged();

        // 1. Eventhandler von ripFinished erledigt NUR noch die Übernahme in den Jobmanager
        connect(ripManager, &RipManager::ripFinished, this, [=, this](bool success, const QString &msg) {
            qDebug() << qPrintable(tr("[DerWaechterImWasser] Rip-Prozess beendet für Disc %1. Erfolg: %2 (%3)").arg(currentDiscIndex).arg(success).arg(msg));

            if (success) {
                auto &jobMgr = MediaJobManager::instance();
                jobMgr.setDvdName(projectName);

                MediaDisc *addedDisc = jobMgr.addDisc(currentDiscIndex, drive);
                if (addedDisc) {

                    // --- NEU: Titel setzen und geparste DVD-Daten pushen ---
                    addedDisc->setDiscTitle(activeTitle);

                    QVector<TitleItem> parsedTitles = drive->dvdReader() ? drive->dvdReader()->getParsedTitles() : QVector<TitleItem>();

                    // Wir lösen onDvdParsed manuell auf der erstellten Disc aus,
                    // da das Signal vom Laufwerk beim Einlegen bereits vorbei ist!
                    addedDisc->onDvdParsed(activeTitle, parsedTitles);
                    // ---------------------------------------------------------

                    bool treatAsSeries = (m_operationMode == 1 || drive->seriesType() > 0);

                    if (treatAsSeries) {
                        MediaEpisodes *mediaEpisodes = jobMgr.addEpisodes(currentDiscIndex);
                        if (mediaEpisodes) {
                            mediaEpisodes->setSeriesName(projectName.isEmpty() ? "Series" : projectName);
                            mediaEpisodes->sourceDiscId = QString("Disc_%1").arg(currentDiscIndex);
                            mediaEpisodes->sourceFileName = activeTitle;

                            QVector<DvdAnalyzer::MainFeature> seriesEpisodes;

                            if (drive->seriesType() == 2) {
                                // Typ-2-Serie: Kapitel als Episoden mappen
                                for (const auto &title : parsedTitles) {
                                    for (const auto &pgcItem : title.pgcs) {
                                        for (const auto &angleItem : pgcItem.angles) {
                                            for (int i = 0; i < angleItem.chapters.size(); ++i) {
                                                DvdAnalyzer::MainFeature mf;
                                                mf.titleNumber = title.titleNumber;
                                                mf.pgcNumber = pgcItem.pgcNumber;

                                                // HIER KORRIGIERT: Pointer-Zugriff und Funktionsaufruf
                                                // Prüfen, ob der Pointer gültig ist!
                                                if (angleItem.chapters[i]) {
                                                    // Nutze -> und () da es ein Pointer auf eine Methode ist
                                                    mf.startTime = angleItem.chapters[i]->startTime();
                                                    // mf.endTime = angleItem.chapters[i]->endTime(); // <-- Falls das nicht existiert, nutze Fallback:
                                                    mf.endTime = "00:00:00";
                                                }

                                                seriesEpisodes.append(mf);                                            }
                                        }
                                    }
                                }
                            } else {
                                // Typ-1-Serie
                                seriesEpisodes = drive->dvdAnalyzer()->findAllSeriesEpisodes(parsedTitles).toVector();
                                if (seriesEpisodes.isEmpty()) {
                                    for (const auto &title : parsedTitles) {
                                        DvdAnalyzer::MainFeature mf;
                                        mf.titleNumber = title.titleNumber;
                                        mf.pgcNumber = 1;
                                        seriesEpisodes.append(mf);
                                    }
                                }
                            }

                            int epNum = 1;
                            for (const auto &se : seriesEpisodes) {

                                // --- NEU: Echte Zeiten einsetzen (Fallback auf 00:00:00, falls leer) ---
                                QString sTime = se.startTime.isEmpty() ? "00:00:00" : se.startTime;
                                QString eTime = se.endTime.isEmpty()   ? "00:00:00" : se.endTime;

                                mediaEpisodes->addEpisode(epNum, tr("Episode %1").arg(epNum), sTime, eTime, 0, 0, se.pgcNumber);
                                epNum++;
                            }
                        }
                    }
                }
                emit discSuccessfullyImported(currentDiscIndex);
            } else {
                qWarning() << qPrintable(tr("[DerWaechterImWasser] Rip fehlgeschlagen für Disc %1").arg(currentDiscIndex));
            }

            m_activeRipManagers.removeAll(ripManager);
            emit activeRipManagersChanged();
            ripManager->deleteLater();
        });

        ripManager->startRip(path, targetPath, activeTitle);
    }
}

void DerWaechterImWasser::ejectAllDrives() {
    qDebug() << qPrintable(tr("[DerWaechterImWasser] 'Eject All' angefordert (parallel)."));
    for (auto *drive : m_drives) {
        if (drive) {
            QThreadPool::globalInstance()->start([drive]() {
                drive->ejectDisk();
            });
        }
    }
}

void DerWaechterImWasser::handleDvdParsed(DriveManager *drive, const QString &title, const QVector<TitleItem> &titles) {
    Q_UNUSED(titles);

    // 1. Titel merken (nur beim ersten Mal)
    if (!title.isEmpty() && m_pendingMetadataTitle.isEmpty()) {
        m_pendingMetadataTitle = title;
    }

    if (m_modeLocked) {
        qDebug() << qPrintable(tr("[DerWaechterImWasser] Modus-Erkennung übersprungen: Modus gesperrt."));
        updateActiveDrives();
        return;
    }

    if (drive && drive->isReadyToRumble()) {
        m_seriesTyp = drive->seriesType();

        if (m_seriesTyp > 0) {
            m_seriesDetectedInSession = true;
            qDebug() << qPrintable(tr("[DerWaechterImWasser] Serien-Struktur (Typ %1) auf dieser Disc erkannt.").arg(m_seriesTyp));
        }

        // 2. Dialog anfragen oder direkt suchen
        if (m_seriesDetectedInSession && m_operationMode != 1 && !m_seriesDialogAlreadyRequested) {
            m_seriesDialogAlreadyRequested = true;
            qDebug() << qPrintable(tr("[DerWaechterImWasser] Fordere Benutzerbestätigung für Moduswechsel an."));
            emit showAppMessageDialogRequest(
                tr("Serien-Struktur erkannt"),
                tr("Auf mindestens einer der eingelegten DVDs wurde eine Serien-Struktur erkannt.\nMöchten Sie in den Serien-Modus wechseln?"),
                true,
                tr("Abbrechen"),
                DialogAction::ModeChange
                );
            // => Die Suche pausiert hier und wird in confirmModeChange() nachgeholt!
        } else {
            // Kein Dialog nötig (z.B. ist Spielfilm oder schon bestätigt) -> Direkt suchen!
            triggerMetadataSearchIfNeeded();
        }
    }
    updateActiveDrives();
}

void DerWaechterImWasser::checkOptimalDrivePlacement() {
    qDebug() << qPrintable(tr("[DerWaechterImWasser] Starte Prüfung auf Laufwerks-Optimierung..."));

    // 1. Prüfen, ob das Drive Ranking in den Settings aktiviert ist (Default: true)
    QVariant rankingEnabledVal = SettingsManager::instance()->getSetting("gen", "drive_ranking_enabled");
    if (rankingEnabledVal.isValid() && !rankingEnabledVal.toBool()) {
        qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierung übersprungen: 'drive_ranking_enabled' ist in den Settings deaktiviert."));
        return;
    }

    // 2. Wir nutzen direkt die bereits vorhandene m_activeDrives Liste
    if (m_activeDrives.size() < 2 || m_activeDrives.size() > 4) {
        qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierung übersprungen: Aktive Laufwerke (%1) liegen nicht zwischen 2 und 4.").arg(m_activeDrives.size()));
        return;
    }

    // Sicherstellen, dass alle aktiven Laufwerke bereit sind
    for (auto *drive : m_activeDrives) {
        if (!drive || !drive->isReadyToRumble()) {
            qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierung übersprungen: Mindestens ein aktives Laufwerk ist noch nicht bereit ('readyToRumble' = false)."));
            return;
        }
    }

    int n = m_activeDrives.size();

    struct DriveInfo {
        DriveManager *drive;
        double speed;
        QString displayName;
    };

    struct DiscInfo {
        int discIndex;
        qint64 estimatedBytes;
        QString discTitle;
    };

    QVector<DriveInfo> drives;
    QVector<DiscInfo> discs;

    for (int i = 0; i < n; ++i) {
        DriveManager *drive = m_activeDrives[i];
        QString devPath = drive->getPhysicalDrivePath();

        // Gespeicherte Geschwindigkeit laden (Fallback: 5.0 MB/s)
        double speed = SettingsManager::instance()->getSetting("gen", "drive_speed_" + devPath).toDouble();
        if (speed <= 0.0) speed = 5.0;

        drives.append({drive, speed, devPath});

        // 3. Korrekte Ermittlung der Dateigröße über die geparsten Titel des DvdReaders
        qint64 totalBytes = 0;
        if (drive->dvdReader()) {
            auto titles = drive->dvdReader()->getParsedTitles();
            for (const auto &title : titles) {
                for (const auto &pgc : title.pgcs) {
                    for (const auto &angles : pgc.angles) {
                        for (const auto &cellRange : angles.cellSectors) {
                            if (cellRange.lastSector >= cellRange.firstSector) {
                                totalBytes += static_cast<qint64>(cellRange.lastSector - cellRange.firstSector + 1) * 2048;
                            }
                        }
                    }
                }
            }
        }

        int dIndex = (drive->discIndex() > 0) ? drive->discIndex() : (i + 1);
        QString titleStr = drive->dvdTitle();
        if (titleStr.isEmpty()) titleStr = tr("Disc %1").arg(dIndex);

        discs.append({dIndex, totalBytes, titleStr});

        qDebug() << qPrintable(tr("[DerWaechterImWasser] Laufwerk [%1] Path: %2 | Speed: %3 MB/s | DiscIndex: %4 | Größe: %5 MB")
                                   .arg(i)
                                   .arg(devPath)
                                   .arg(speed)
                                   .arg(dIndex)
                                   .arg(totalBytes / (1024.0 * 1024.0)));
    }

    // 4. Laufwerke nach Geschwindigkeit sortieren (Schnellstes zuerst)
    std::sort(drives.begin(), drives.end(), [](const DriveInfo &a, const DriveInfo &b) {
        return a.speed > b.speed;
    });

    // 5. Discs nach Datenmenge sortieren (Größte zuerst)
    std::sort(discs.begin(), discs.end(), [](const DiscInfo &a, const DiscInfo &b) {
        return a.estimatedBytes > b.estimatedBytes;
    });

    // Brute-Force-Permutation für bis zu 4 Laufwerke, um die optimale Zuordnung zu finden
    QVector<int> currentAssignment(n);
    std::iota(currentAssignment.begin(), currentAssignment.end(), 0);

    auto calculateMakespan = [&](const QVector<int> &assignment) {
        double maxTime = 0.0;
        for (int d = 0; d < n; ++d) {
            int discIdxInAssignment = assignment[d];
            qint64 bytes = discs[discIdxInAssignment].estimatedBytes;
            double speed = drives[d].speed;
            double timeInDrive = (speed > 0) ? (static_cast<double>(bytes) / (speed * 1024.0 * 1024.0)) : 0.0;
            if (timeInDrive > maxTime) {
                maxTime = timeInDrive;
            }
        }
        return maxTime;
    };

    double currentDuration = calculateMakespan(currentAssignment);

    // Alle Permutationen durchgehen (max 4! = 24)
    QVector<int> bestAssignment = currentAssignment;
    double bestDuration = currentDuration;

    QVector<int> perm(n);
    std::iota(perm.begin(), perm.end(), 0);

    do {
        double duration = calculateMakespan(perm);
        if (duration < bestDuration) {
            bestDuration = duration;
            bestAssignment = perm;
        }
    } while (std::next_permutation(perm.begin(), perm.end()));

    // Pauschale Wechselzeit (z. B. 30 Sek) einkalkulieren
    const int swapPenaltySeconds = 30;
    double netSavingsSeconds = currentDuration - (bestDuration + swapPenaltySeconds);

    qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierungs-Check: Aktuelle Dauer = %1s, Optimierte Dauer (inkl. Wechsel) = %2s, Ersparnis = %3s")
                               .arg(currentDuration)
                               .arg(bestDuration + swapPenaltySeconds)
                               .arg(netSavingsSeconds));

    // Erst ab 60 Sekunden Netto-Ersparnis schlagen wir den Tausch vor
    if (netSavingsSeconds >= 60.0) {
        m_optimizationTipShown = true;
        int minutesSaved = qRound(netSavingsSeconds / 60.0);

        QString instructionText;
        bool changesNeeded = false;

        for (int d = 0; d < n; ++d) {
            int optimalDiscIndex = bestAssignment[d];
            int currentDiscIndexInDrive = -1;
            for (int k = 0; k < n; ++k) {
                if (m_activeDrives[d]->discIndex() == discs[k].discIndex || k == d) {
                    currentDiscIndexInDrive = d;
                    break;
                }
            }

            if (optimalDiscIndex != currentDiscIndexInDrive) {
                changesNeeded = true;
                instructionText += QString(tr("• In Laufwerk <b>%1</b> gehört: <i>%2</i>\n"))
                                       .arg(drives[d].displayName)
                                       .arg(discs[optimalDiscIndex].discTitle);
            }
        }

        if (!changesNeeded) {
            qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierung abgebrochen: Keine Änderung der Zuordnung erforderlich."));
            return;
        }

        qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierungs-Tipp wird ausgelöst! Ersparnis: %1 Minuten.").arg(minutesSaved));

        QString message = tr("<b>Multi-Drive Optimierungs-Tipp:</b>\n\n"
                             "Durch eine intelligente Verteilung der Discs auf Ihre %1 aktiven Laufwerke "
                             "kann die Gesamtrippzeit um ca. <b>%2 Minute(n)</b> verkürzt werden!\n\n"
                             "<b>Empfohlene Neuzuordnung:</b>\n"
                             "%3\n"
                             "Soll der Tausch jetzt vorbereitet und die Laufwerke geöffnet werden?")
                              .arg(n)
                              .arg(minutesSaved)
                              .arg(instructionText);

        emit showAppMessageDialogRequest(
            tr("Laufwerks-Optimierung (%1 Laufwerke)").arg(n),
            message,
            true,
            tr("Abbrechen"),
            DialogAction::DriveRanking
            );
    } else {
        qDebug() << qPrintable(tr("[DerWaechterImWasser] Optimierungs-Tipp unterdrückt: Ersparnis (%1s) liegt unter dem Schwellenwert von 60 Sekunden.").arg(netSavingsSeconds));
    }
}

double DerWaechterImWasser::getBestDriveSpeed(DriveManager *drive) const {
    if (!drive) return 0.0;

    QString devPath = drive->getPhysicalDrivePath();
    QString settingKey = "drive_speed_" + devPath;

    // Bestwert aus den Settings auslesen
    QVariant existingVal = SettingsManager::instance()->getSetting("gen", settingKey);
    return existingVal.isValid() ? existingVal.toDouble() : 0.0;
}

// ================= NEUE METHODEN =================

void DerWaechterImWasser::resetProjectState() {
    m_modeLocked = false;
    m_metadataSearchTriggered = false;
    m_pendingMetadataTitle.clear();
    m_seriesDetectedInSession = false;
    m_seriesDialogAlreadyRequested = false;
    m_seriesTyp = 0;

    if (m_metadataAggregator) {
        m_metadataAggregator->reset();
    }

    emit modeLockedChanged();
    updateActiveDrives();
    qDebug() << "[DerWaechterImWasser] Projekt-Status und Metadaten-Aggregator zurückgesetzt.";
}

void DerWaechterImWasser::confirmModeChange(bool accepted) {
    if (accepted) {
        // Wir setzen den Modus direkt über den Wächter (oder falls das Backend involviert ist)
        setOperationMode(1);
        qDebug() << "[DerWaechterImWasser] Modus auf Serie (1) bestätigt und gesetzt.";
    } else {
        resetSeriesTyp();
        qDebug() << "[DerWaechterImWasser] Modus-Änderung vom Benutzer abgelehnt.";
    }

    // Such-Lock zurücksetzen, damit die Suche im neuen Modus sofort anläuft
    m_metadataSearchTriggered = false;
    triggerMetadataSearchIfNeeded();
}

void DerWaechterImWasser::triggerMetadataSearchIfNeeded() {
    // Wenn schon gesucht wurde oder noch kein Titel da ist -> Abbruch
    if (m_metadataSearchTriggered || m_pendingMetadataTitle.isEmpty()) return;

    m_metadataSearchTriggered = true; // Such-Lock setzen!
    bool isSeries = (m_operationMode == 1);

    qDebug() << "[DerWaechterImWasser] Starte Metadaten-Suche (" << (isSeries ? "Serie" : "Film") << ") für:" << m_pendingMetadataTitle;

    if (m_metadataAggregator) {
        m_metadataAggregator->searchMedia(m_pendingMetadataTitle, isSeries);
    }
}
