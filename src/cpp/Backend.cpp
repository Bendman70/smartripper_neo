#include <QDebug>
#include <QNetworkInformation>
#include <QRegularExpression>

#include "Backend.h"
#include "system/SystemIntegration.h"
#include "metadata/MetadataAggregator.h"
#include "DriveManager.h"
#include "RipManager.h"

Backend::Backend(QObject *parent) : QObject(parent) {
    //System initialisieren
    m_systemIntegration.reset(SystemIntegration::createInstance(this));
    m_systemIntegration->suppressAutoPlay();

    // Netzwerk-Informationen initialisieren
    if (QNetworkInformation::loadDefaultBackend()) {
        connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged,
                this, &Backend::onlineChanged);
    }

    // Instantiierung der zentralen Manager-Suite
    m_treeManager = new TreeManager(this);
    m_chapterManager = new ChapterManager(this);
    m_streamManager = new StreamManager(this);
    m_filterManager = new FilterManager(this);
    m_codecManager = new CodecManager(this);
    m_metadataAggregator = new MetadataAggregator(this);

    // Signal für das finale, aggregierte & gemergte Ergebnis abfangen
    connect(m_metadataAggregator, &MetadataAggregator::bestMetadataSelected,
            this, [this](const MediaMetadata &bestMeta) {

                qDebug() << "==================================================";
                qDebug() << "[Backend] === FINALES GESAMT-RESULTAT (ANGEREICHERT) ===";
                qDebug() << "[Backend] Gewählter Master-Provider :" << bestMeta.providerName;
                qDebug() << "[Backend] Titel                     :" << bestMeta.title;
                qDebug() << "[Backend] Originaltitel             :" << bestMeta.originalTitle;
                qDebug() << "[Backend] Jahr / Release            :" << bestMeta.releaseDate;
                qDebug() << "[Backend] Cover-URL                 :" << bestMeta.coverArtUrl;
                qDebug() << "[Backend] Inhaltsangabe (Plot)      :" << (bestMeta.synopsis.isEmpty() ? "Keine" : "Vorhanden (" + QString::number(bestMeta.synopsis.length()) + " Zeichen)");
                qDebug() << "[Backend] Ist Serie                 :" << (bestMeta.isSeries ? "Ja" : "Nein");
                qDebug() << "[Backend] Anzahl Episoden           :" << bestMeta.episodes.size();
                qDebug() << "==================================================";

                // TODO: Hier werden die Daten später auf den MediaJobManager / MediaJobs übertragen!
            });

    connect(m_metadataAggregator, &MetadataAggregator::searchFailed,
            this, [](const QString &reason) {
                qWarning() << "[Backend] Metadata-Suche fehlgeschlagen:" << reason;
            });

    // Signal-Verbindung für das Einlesen der DVD
    connect(&DvdReader::instance(), &DvdReader::dvdParsed, this, &Backend::handleDvdParsed);

    // Automatisch DVD neu einlesen, wenn DriveManager einen Medienwechsel meldet
    connect(&DriveManager::instance(), &DriveManager::mediaChanged, this, &Backend::reloadDvd);
}

Backend::~Backend(){
    m_systemIntegration->restoreAutoPlay();
}

TreeManager* Backend::treeManager() const {
    return m_treeManager;
}

ChapterManager* Backend::chapterManager() const {
    return m_chapterManager;
}

StreamManager* Backend::streamManager() const {
    return m_streamManager;
}

FilterManager* Backend::filterManager() const {
    return m_filterManager;
}

CodecManager* Backend::codecManager() const {
    return m_codecManager;
}

MediaJobManager* Backend::mediaJobManager() const {
    return &MediaJobManager::instance();
}

DriveManager* Backend::driveManager() const {
    return &DriveManager::instance();
}

RipManager* Backend::ripManager() const {
    return &RipManager::instance();
}

void Backend::prepareCodecOptionsForActiveStream(const QString &streamType) {
    // Logik zur Aufbereitung der Codec-Optionen für den Stream-Typ
}

int Backend::operationMode() const {
    return m_operationMode;
}

void Backend::setOperationMode(int mode) {
    if (m_operationMode != mode) {
        m_operationMode = mode;
        emit operationModeChanged();
    }
}

void Backend::confirmModeChange(bool accepted) {
    if (accepted) {
        setOperationMode(m_pendingDetectedMode);
        emit appendToConsole(QString("[Backend] Modus auf %1 geändert.").arg(m_pendingDetectedMode));
    } else {
        emit appendToConsole("[Backend] Modus-Änderung vom Benutzer abgelehnt.");
    }
}

void Backend::handleDiskChangeConfirmed() {
    emit appendToConsole("[Backend] Diskwechsel angefordert. Öffne Laufwerk...");
    if (driveManager()) {
        driveManager()->ejectDrive();
    }
}

QString Backend::getSystemMountPoint() {
    return DvdReader::instance().getSystemMountPoint();
}

void Backend::reloadDvd() {
    QString mountPoint = DriveManager::instance().getSystemMountPoint();
    emit appendToConsole(QString("[Backend] Lese DVD neu ein von: %1").arg(mountPoint));

    if (!mountPoint.isEmpty()) {
        DvdReader::instance().openAndParseDvd(mountPoint);
    } else {
        qWarning() << "[Backend] Kein Mountpunkt gefunden, DVD kann nicht eingelesen werden.";
    }
}

void Backend::handleDvdParsed(const QString &title, const QVector<TitleItem> &titles) {
    emit appendToConsole(QString("[Backend] DVD erfolgreich eingelesen: %1 (%2 Titel)").arg(title).arg(titles.size()));

    // 1. Titel und Rohdaten im Backend sichern
    m_dvdTitle = title;
    m_dvdPath = DvdReader::instance().getSystemMountPoint();

    // Sicherheitsprüfung: Passt die eingelegte Disk zum aktuellen Index?
    if (!validateDiscIndexVsTitle(m_discIndex, title)) {
        return; // Bei Inkonsistenz abbrechen, Dialog wurde durch validateDiscIndexVsTitle ausgelöst
    }

    qDebug() << "[Backend] m_dvdPath:" << m_dvdPath;
    emit dvdTitleChanged();
    emit dvdPathChanged();
    emit suggestTitle(title);

    m_parsedTitles = titles;

    DvdAnalyzer::OperationMode detectedMode = DvdAnalyzer::determineOperationMode(titles.toList());
    bool isSeries = (detectedMode == DvdAnalyzer::ModeSeries);

    // 2. Metadaten-Abfrage über den Aggregator im Hintergrund starten (nur bei der 1. Disk)
    if (m_discIndex == 0 && m_metadataAggregator && !title.isEmpty()) {
        qDebug() << "[Backend] Starte automatische Metadaten-Abfrage für:" << title << "(Serien-Modus:" << isSeries << ")";
        m_metadataAggregator->searchMedia(title, isSeries);
    } else {
        qDebug() << "[Backend] Folgedisk erkannt (Index > 0). Überspringe Online-Metadatensuche, Header stehen fest.";
    }

    // 3. UI-Modus abgleichen
    if (m_operationMode != static_cast<int>(detectedMode)) {
        m_pendingDetectedMode = static_cast<int>(detectedMode);
        QString modeNameDetected = isSeries ? "Serie" : "Spielfilm";

        QString message = QString("Es wurde auf der DVD eine %1 detektiert, soll der Verarbeitungsmodus auf %1 geändert werden?")
                              .arg(modeNameDetected);

        emit showAppDialog("Modus-Konflikt", message, 1, true); // Level 1 = Warning mit Abbrechen-Button
    }
}

// Prüfung ob INet vorhanden ist
bool Backend::isOnline() const {
    if (QNetworkInformation::instance()) {
        auto reachability = QNetworkInformation::instance()->reachability();
        return reachability == QNetworkInformation::Reachability::Online;
    }
    return true;
}

void Backend::addDisc(const QString &customTitle, const QString &sourcePath) {
    m_discIndex++;

    QString path = sourcePath;
    if (path.isEmpty()) {
        path = getSystemMountPoint();
    }
    if (path.isEmpty()) {
        path = "/dev/sr0";
    }

    // 1. Finale Metadaten oder bestehenden Projekttitel nutzen
    MediaMetadata finalMeta = m_metadataAggregator ? m_metadataAggregator->getFinalMetadata() : MediaMetadata();

    QString activeTitle;
    if (m_discIndex > 1 && !mediaJobManager()->dvdName().isEmpty()) {
        activeTitle = mediaJobManager()->dvdName();
    } else {
        activeTitle = customTitle.isEmpty() ? (finalMeta.title.isEmpty() ? m_dvdTitle : finalMeta.title) : customTitle;
    }

    auto *jobMgr = mediaJobManager();
    jobMgr->setDvdName(activeTitle);

    // --- PRÜFUNG: Existiert diese DVD / dieser Name bereits im JobManager? ---
    MediaDisc *activeDisc = nullptr;
    QString targetBasePath = "";

    int existingDiscIndex = -1;
    const auto &existingDiscs = jobMgr->discs();
    for (int i = 0; i < existingDiscs.size(); ++i) {
        if (auto *d = qobject_cast<MediaDisc*>(existingDiscs.at(i))) {
            if (d->discName() == activeTitle) {
                existingDiscIndex = i;
                activeDisc = d;
                break;
            }
        }
    }

    if (activeDisc) {
        emit appendToConsole(QString("[Backend] DVD '%1' bereits im Projekt vorhanden (Disc-Slot %2). Verwende bestehende Struktur.").arg(activeTitle).arg(existingDiscIndex + 1));
        jobMgr->setActiveDiscIndex(existingDiscIndex);
        targetBasePath = activeDisc->targetPath();
    } else {
        QString uniqueFolderName = activeTitle;

        if(!DriveManager::instance().isWorkingDirectoryPrepared())
            targetBasePath = DriveManager::instance().prepareWorkingDirectory(uniqueFolderName);
        else
            targetBasePath = DriveManager::instance().getMovieDirPath();

        emit appendToConsole(QString("[Backend] Füge neue Disk hinzu von: %1 mit Titel: %2").arg(path, activeTitle));

        activeDisc = jobMgr->addDisc(activeTitle, targetBasePath);
        jobMgr->setActiveDiscIndex(jobMgr->discs().size() - 1);
    }

    // =========================================================================
    // 2. Rohdaten vom DvdReader in den JobManager schreiben (inkl. Kapitel & Streams)
    // =========================================================================
    if (activeDisc && activeDisc->jobs().isEmpty()) {
        auto titles = DvdReader::instance().getParsedTitles();

        for (int tIdx = 0; tIdx < titles.size(); ++tIdx) {
            const auto &titleItem = titles.at(tIdx);

            for (int pIdx = 0; pIdx < titleItem.pgcs.size(); ++pIdx) {
                const auto &pgcItem = titleItem.pgcs.at(pIdx);

                for (int aIdx = 0; aIdx < pgcItem.angles.size(); ++aIdx) {
                    const auto &angleItem = pgcItem.angles.at(aIdx);

                    QString jobTitleText = QString("Titel %1 (PGC %2, Winkel %3)")
                                               .arg(titleItem.titleNumber)
                                               .arg(pIdx + 1)
                                               .arg(angleItem.angleNumber);

                    MediaJob *job = jobMgr->addJob(
                        titleItem.titleNumber,
                        pIdx + 1,
                        angleItem.angleNumber,
                        jobTitleText,
                        angleItem.duration
                        );

                    for (const auto &chap : angleItem.chapters) {
                        QString capName = chap->name().trimmed();
                        if (capName.isEmpty()) {
                            capName = QString("Kapitel %1").arg(chap->index());
                        }

                        job->addChapter(new ChapterItem(
                            chap->index(),
                            chap->startTime().isEmpty() ? "00:00:00" : chap->startTime(),
                            chap->startFrame(),
                            capName,
                            job
                            ));
                    }

                    int streamIndexCounter = 0;
                    job->addStream(streamIndexCounter++, "Video", "MPEG-2", 0, "", 0, false);

                    for (const auto &audio : angleItem.audioStreams) {
                        QString formatName;
                        switch (audio.audioFormat) {
                        case 0: formatName = "AC3"; break;
                        case 2: formatName = "MPEG"; break;
                        case 3: formatName = "LPCM"; break;
                        case 4:
                        case 6: formatName = "DTS"; break;
                        default: formatName = QString("Format-%1").arg(audio.audioFormat); break;
                        }

                        QString langCode = QString::fromLatin1(audio.languageCode, 2).trimmed();
                        if (langCode.isEmpty()) langCode = "de";

                        job->addStream(streamIndexCounter++, "Audio", formatName, audio.channels, langCode, 0, false);
                    }

                    for (const auto &sub : angleItem.subtitleStreams) {
                        QString subLang = QString::fromLatin1(sub.languageCode, 2).trimmed();
                        if (subLang.isEmpty()) {
                            subLang = "de";
                        }
                        job->addStream(streamIndexCounter++, "Untertitel", "", 0, subLang, 0, false);
                    }
                }
            }
        }
    }

    if (jobMgr->rowCount() > 0) {
        jobMgr->setActiveJobIndex(0);
    }

    // --- TREEMANAGER AKTUALISIEREN ---
    if (m_treeManager) {
        m_treeManager->rebuildFromJobManager();
    }

    qDebug() << "[MediaJobManager] DVD-Struktur verarbeitet. Total Discs im Projekt:" << jobMgr->discs().size();

    // =========================================================================
    // 3. RIP-ROUTINE STARTEN
    // =========================================================================
    emit appendToConsole(QString("[Backend] Starte Rip-Routine für Disc: %1").arg(activeTitle));
    QString targetPath = DriveManager::instance().addDiscPath(m_discIndex);
    RipManager::instance().startRip(path, targetPath, activeTitle);
}

void Backend::clearProject(bool resetSettings) {
    qDebug() << "[Backend] Projekt wird zurückgesetzt (Reset-Settings:" << resetSettings << ")";

    m_discIndex = 0;

    DriveManager::instance().cleanupWorkingDirectory();

    if (mediaJobManager()) {
        mediaJobManager()->clearAll();
    }

    if (m_metadataAggregator) {
        m_metadataAggregator->reset();
    }

    emit appendToConsole("[Backend] Projekt erfolgreich zurückgesetzt.");
}

bool Backend::validateDiscIndexVsTitle(int discIndex, const QString &title) {
    int expectedVol = discIndex + 1;

    QRegularExpression volRegex("(?:VOL|DISC|PART|CD|TEIL)[\\s_.-]*(\\d+)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch match = volRegex.match(title);

    if (match.hasMatch()) {
        int detectedVol = match.captured(1).toInt();
        if (detectedVol > 0 && detectedVol != expectedVol) {
            QString warningMsg = QString("WARNUNG: Mismatch erkannt! Erwartet wird Disk %1, aber der Titel '%2' deutet auf Vol %3 hin.")
            .arg(expectedVol).arg(title).arg(detectedVol);

            qWarning() << "[Backend]" << warningMsg;
            emit appendToConsole(warningMsg);

            // Dialog auslösen
            emit showAppDialog(
                "Konsistenzprüfung",
                QString("Die eingelegte Disk stimmt nicht mit der erwarteten Volumen-Struktur überein.\n\nErwartet: Disk %1\nErkannt: Disk %3\n\nBitte legen Sie die korrekte Disk ein und klicken Sie auf 'Diskwechsel'.")
                    .arg(expectedVol).arg(detectedVol),
                1,    // Warning-Level
                true  // Abbrechen-Button anzeigen
                );

            return false;
        }
    }
    return true;
}