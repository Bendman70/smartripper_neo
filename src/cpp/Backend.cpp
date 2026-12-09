#include <QDebug>
#include <QNetworkInformation>
#include <QRegularExpression>
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QTimer>

#include "Backend.h"
#include "system/SystemIntegration.h"
#include "metadata/MetadataAggregator.h"
#include "MediaJobManager.h"
#include "DialogAction.h"
#include "Strukturmanager.h"
#include "MetadataManager.h"

Backend::Backend(QObject *parent) : QObject(parent) {
    // ============================================================
    // 1. SYSTEM & NETZWERK INITIALISIERUNG
    // ============================================================
    m_systemIntegration.reset(SystemIntegration::createInstance());
    if (m_systemIntegration) {
        m_systemIntegration->suppressAutoPlay();
    }

    if (QNetworkInformation::loadDefaultBackend()) {
        connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged,
                this, &Backend::onlineChanged);
    }

    // ============================================================
    // 2. MANAGER & WÄCHTER INITIALISIERUNG
    // ============================================================
    try {
        m_workspaceManager = &WorkspaceManager::instance();
        m_workspaceManager->setJobManager(&MediaJobManager::instance());
    } catch (const SmartripperException &e) {
        m_workspaceManager = nullptr;
        const QString message = tr("Der Arbeitsbereich konnte nicht initialisiert werden:\n%1").arg(e.qMessage());
        QTimer::singleShot(0, this, [this, message]() {
            emit appendToConsole(message);
            emit showAppDialog(tr("Festplatten-Fehler"), message, 2, false);
        });
    } catch (const std::exception &e) {
        m_workspaceManager = nullptr;
        const QString message = tr("Der Arbeitsbereich konnte nicht initialisiert werden:\n%1")
                                    .arg(QString::fromUtf8(e.what()));
        QTimer::singleShot(0, this, [this, message]() {
            emit appendToConsole(message);
            emit showAppDialog(tr("Festplatten-Fehler"), message, 2, false);
        });
    }

    m_waechter = new DerWaechterImWasser(m_workspaceManager, this);

    connect(m_waechter, &DerWaechterImWasser::drivesChanged, this, &Backend::drivesChanged);
    connect(m_waechter, &DerWaechterImWasser::activeDrivesChanged,
            this, &Backend::updateSourceValidity);
    connect(m_waechter, &DerWaechterImWasser::discsSequenceValidChanged,
            this, &Backend::updateSourceValidity);
    connect(m_waechter, &DerWaechterImWasser::operationModeChanged, this, [this]() {
        m_operationMode = m_waechter->operationMode();
        emit operationModeChanged();
    });
    connect(m_waechter, &DerWaechterImWasser::modeLockedChanged, this, [this]() {
        emit modeLockedChanged();
        emit canStartChanged();
    });

    m_treeManager = new TreeManager(this);
    m_episodeTreeManager = new EpisodeTreeManager(this);
    m_streamManager = new StreamManager(this);
    m_filterManager = new FilterManager(this);
    m_codecManager = new CodecManager(this);
    m_messageBoxHandler = new AppMessageBoxHandler(this);

    connect(m_codecManager, &CodecManager::availableCodecsChanged,
            this, &Backend::availableCodecsChanged);
    connect(m_streamManager, &StreamManager::activeStreamIndexChanged,
            this, &Backend::updateActiveStreamProperties);

    // Initialisierung der neuen Manager
    m_strukturmanager = new Strukturmanager(m_treeManager, m_episodeTreeManager, this);
    m_metadataManager = new MetadataManager(m_waechter->aggregator(), this);
    MediaJobManager::instance().setMetadataAggregator(m_waechter->aggregator());

    // ============================================================
    // 3. SIGNAL VERKNÜPFUNGEN
    // ============================================================

    connect(m_waechter, &DerWaechterImWasser::showAppMessageDialogRequest,
            this, [=](const QString &title, const QString &message, bool okVisible, const QString &cancelText, DialogAction actionType) {
                Q_UNUSED(cancelText);
                m_messageBoxHandler->enqueueDialog(title, message, 1, okVisible, actionType);
            });

    connect(m_messageBoxHandler, &AppMessageBoxHandler::showAppDialogRequest,
            this, &Backend::showAppDialog);

    connect(m_messageBoxHandler, &AppMessageBoxHandler::dialogActionConfirmed, this, [=](DialogAction action, bool accepted) {
        switch (action) {
        case DialogAction::DriveRanking:
            if (m_waechter) m_waechter->confirmDriveOptimization(accepted);
            break;
        case DialogAction::ModeChange:
            if (m_waechter) {
                m_waechter->confirmModeChange(accepted);
                if (accepted) {
                    setOperationMode(1);
                }
            }
            break;
        case DialogAction::RecoverySession:
            if (accepted) {
                loadRecoverySession();
            } else {
                discardRecoverySession();
            }
            break;
        case DialogAction::LoadSession:
            if (accepted && !m_pendingFileUrl.isEmpty()) {
                loadSessionFromFile(m_pendingFileUrl);
            }
            m_pendingFileUrl.clear();
            break;
        case DialogAction::SaveSession:
            if (accepted && !m_pendingFileUrl.isEmpty()) {
                saveSessionToFile(m_pendingFileUrl.toString());
            }
            m_pendingFileUrl.clear();
            break;
        case DialogAction::None:
        default:
            break;
        }
    });

    connect(m_waechter, &DerWaechterImWasser::discSuccessfullyImported, this, [this](int discIndex) {
        auto &jobManager = MediaJobManager::instance();
        auto *activeDisc = jobManager.activeDisc();
        if (!activeDisc) {
            const QList<MediaDisc*> discs = jobManager.discs();
            for (int i = 0; i < discs.size(); ++i) {
                if (discs.at(i) && discs.at(i)->discIndex() == discIndex) {
                    jobManager.setActiveDiscIndex(i);
                    activeDisc = discs.at(i);
                    break;
                }
            }
        }
        if (activeDisc) {
            auto jobs = activeDisc->jobs();
            for (auto &job : jobs) {
                job->setExportedToTs(true);
                job->setSelectedForRip(true);
            }
            activeDisc->setJobs(jobs);
        }

        if (m_treeManager) {
            m_treeManager->rebuildFromJobManager();
        }
        if (m_episodeTreeManager) {
            m_episodeTreeManager->rebuildFromJobManager();
        }
    });

    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit,
            this, &Backend::autoSaveSession);

    // Titel-Vorschläge vom MetadataManager an das Backend weiterleiten
    connect(m_metadataManager, &MetadataManager::suggestTitle,
            this, &Backend::suggestTitle);

    connect(&MediaJobManager::instance(), &MediaJobManager::activeDiscIndexChanged,
            this, &Backend::refreshStreamsFromActiveJob);
    connect(&MediaJobManager::instance(), &MediaJobManager::discsChanged,
            this, &Backend::refreshStreamsFromActiveJob);

    connect(m_treeManager, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &topLeft, const QModelIndex &bottomRight, const QList<int> &roles) {
                if (!roles.isEmpty() && !roles.contains(TreeManager::IsSelectedRole)) {
                    return;
                }
                for (int row = topLeft.row(); row <= bottomRight.row(); ++row) {
                    const QModelIndex idx = m_treeManager->index(row, 0);
                    if (!m_treeManager->data(idx, TreeManager::IsSelectedRole).toBool()) {
                        continue;
                    }
                    const int titleIndex = m_treeManager->data(idx, TreeManager::TitleIndexRole).toInt();
                    const int pgcIndex = m_treeManager->data(idx, TreeManager::PgcIndexRole).toInt();
                    auto &jobManager = MediaJobManager::instance();
                    for (MediaDisc *disc : jobManager.discs()) {
                        if (!disc) continue;
                        for (RipJob *job : disc->jobs()) {
                            if (job && job->titleIndex() == titleIndex && job->chainIndex() == pgcIndex) {
                                m_streamManager->setStreams(job->streams());
                                updateActiveStreamProperties();
                                return;
                            }
                        }
                    }
                }
            });

    m_operationMode = m_waechter->operationMode();
    if (m_workspaceManager) {
        m_targetPath = m_workspaceManager->getTargetBasePath();
        updateTargetValidity(m_workspaceManager->isTargetBasePathValid(m_targetPath));
    }
    updateActiveStreamProperties();
    updateSourceValidity();
}

Backend::~Backend() {
    MediaJobManager::instance().setMetadataAggregator(nullptr);
}

void Backend::handleDialogResponse(bool accepted) {
    if (m_messageBoxHandler) {
        m_messageBoxHandler->handleResponse(accepted);
    }
}

void Backend::prepareCodecOptionsForActiveStream() {
    updateActiveStreamProperties();
    if (m_codecManager) {
        m_codecManager->loadCodecsForStreamType(m_activeStreamType);
    }
}

QVariantList Backend::availableCodecs() const {
    return m_codecManager ? m_codecManager->availableCodecs() : QVariantList();
}

bool Backend::saveCodecConfiguration(const QString &streamId, const QString &codecId, const QString &preset) {
    if (!m_streamManager || !m_codecManager || codecId.trimmed().isEmpty()) {
        return false;
    }

    int streamIndex = activeStreamIndexForId(streamId);
    if (streamIndex < 0) {
        return false;
    }

    MediaStreamData *stream = m_streamManager->getStream(streamIndex);
    if (!stream) {
        return false;
    }

    m_codecManager->loadCodecsForStreamType(stream->streamType());
    bool knownCodec = false;
    const QVariantList codecs = m_codecManager->availableCodecs();
    for (const QVariant &entry : codecs) {
        if (entry.toMap().value(QStringLiteral("id")).toString() == codecId) {
            knownCodec = true;
            break;
        }
    }
    if (!knownCodec) {
        return false;
    }

    m_streamManager->setActiveStreamIndex(streamIndex);
    stream->setTargetCodec(codecId);

    QJsonObject profile = m_codecManager->loadProfileFromSettings();
    QJsonObject streamProfiles = profile.value(QStringLiteral("streams")).toObject();
    streamProfiles.insert(streamId, QJsonObject{
                                         {QStringLiteral("codec"), codecId},
                                         {QStringLiteral("preset"), preset}
                                     });
    profile.insert(QStringLiteral("streams"), streamProfiles);
    m_codecManager->saveProfileToSettings(profile);

    updateActiveStreamProperties();
    return true;
}

int Backend::activeStreamIndexForId(const QString &streamId) const {
    if (!m_streamManager) {
        return -1;
    }

    if (streamId.isEmpty()) {
        return m_streamManager->activeStreamIndex();
    }

    bool ok = false;
    const int numericId = streamId.toInt(&ok);
    if (!ok) {
        return -1;
    }

    for (int i = 0; i < m_streamManager->rowCount(); ++i) {
        MediaStreamData *stream = m_streamManager->getStream(i);
        if (stream && stream->streamIndex() == numericId) {
            return i;
        }
    }
    return -1;
}

void Backend::updateActiveStreamProperties() {
    QString streamType = QStringLiteral("VIDEO");
    QString streamId;

    if (m_streamManager && m_streamManager->activeStreamIndex() >= 0) {
        MediaStreamData *stream = m_streamManager->getStream(m_streamManager->activeStreamIndex());
        if (stream) {
            streamType = stream->streamType().toUpper();
            streamId = QString::number(stream->streamIndex());
        }
    }

    if (m_activeStreamType == streamType && m_activeStreamId == streamId) {
        return;
    }
    m_activeStreamType = streamType;
    m_activeStreamId = streamId;
    emit activeStreamChanged();
}

void Backend::refreshStreamsFromActiveJob() {
    MediaDisc *disc = MediaJobManager::instance().activeDisc();
    if (!disc) {
        m_streamManager->clearStreams();
        updateActiveStreamProperties();
        return;
    }

    const QList<RipJob*> jobs = disc->jobs();
    for (RipJob *job : jobs) {
        if (job && !job->streams().isEmpty()) {
            m_streamManager->setStreams(job->streams());
            updateActiveStreamProperties();
            return;
        }
    }

    m_streamManager->clearStreams();
    updateActiveStreamProperties();
}

void Backend::updateSourceValidity() {
    const bool valid = m_waechter && !m_waechter->getActiveDrives().isEmpty();
    if (m_hasValidSource == valid) {
        return;
    }
    m_hasValidSource = valid;
    emit hasValidSourceChanged();
    emit canStartChanged();
}

void Backend::updateTargetValidity(bool valid) {
    if (m_hasValidTarget == valid) {
        return;
    }
    m_hasValidTarget = valid;
    emit hasValidTargetChanged();
    emit canStartChanged();
}

void Backend::setTargetPath(const QString &path) {
    QString normalized = path.trimmed();
    if (normalized.startsWith(QLatin1String("file://"))) {
        normalized = QUrl(normalized).toLocalFile();
    }
    if (!normalized.isEmpty()) {
        normalized = QDir::cleanPath(QDir::fromNativeSeparators(normalized));
    }

    if (m_targetPath != normalized) {
        m_targetPath = normalized;
        emit targetPathChanged();
    }

    bool valid = false;
    if (m_workspaceManager && !normalized.isEmpty()) {
        valid = m_workspaceManager->setTargetBasePath(normalized);
    }
    updateTargetValidity(valid);
}

bool Backend::startRip(const QString &projectName, const QString &targetPath) {
    if (!targetPath.isEmpty() && targetPath != m_targetPath) {
        setTargetPath(targetPath);
    }
    if (!hasValidSource() || !m_hasValidTarget || !m_waechter) {
        return false;
    }

    m_waechter->startRip(projectName, m_targetPath);
    return true;
}

int Backend::operationMode() const {
    return m_operationMode;
}

bool Backend::setOperationMode(int mode) {
    if (!m_waechter || m_waechter->modeLocked()) {
        return false;
    }

    m_waechter->setOperationMode(mode);
    m_operationMode = m_waechter->operationMode();
    return m_operationMode == mode;
}

bool Backend::modeLocked() const {
    return m_waechter && m_waechter->modeLocked();
}

QVector<DriveManager*> Backend::drives() const {
    if (m_waechter) {
        return m_waechter->getDrives();
    }
    return QVector<DriveManager*>();
}

void Backend::handleDiskChangeConfirmed() {
    emit appendToConsole(tr("[Backend] Diskwechsel angefordert. Laufwerkslogik wird über den Wächter gesteuert."));
}

void Backend::handleDvdParsed(const QString &title, const QVector<TitleItem> &titles) {
    emit appendToConsole(tr("[Backend] DVD erfolgreich eingelesen: %1 (%2 Titel)").arg(title).arg(titles.size()));

    if (!validateDiscIndexVsTitle(m_discIndex, title)) {
        return;
    }

    emit suggestTitle(title);
    Q_UNUSED(titles);
}

bool Backend::isOnline() const {
    if (QNetworkInformation::instance()) {
        auto reachability = QNetworkInformation::instance()->reachability();
        return reachability == QNetworkInformation::Reachability::Online;
    }
    return true;
}

void Backend::addToProject(const QString &sourcePath, const QString &customTitle) {
    Q_UNUSED(sourcePath);
    Q_UNUSED(customTitle);

    QString projectName = mediaJobManager()->dvdName();
    if (projectName.isEmpty()) {
        projectName = tr("Unbenanntes_Medium");
    }

    if (m_workspaceManager) {
        try {
            m_workspaceManager->prepareProjectWorkspace(projectName);
        } catch (const CriticalHDDException &e) {
            emit showAppDialog(tr("Festplatten-Fehler"), QString::fromUtf8(e.what()), 2, false);
            return;
        }
    }

    if (m_waechter) {
        m_waechter->startRip(projectName, m_targetPath);
    }
}

void Backend::clearProject(bool resetSettings) {
    Q_UNUSED(resetSettings);
    m_discIndex = 0;

    if (m_waechter) m_waechter->resetProjectState();
    if (m_workspaceManager) m_workspaceManager->performSmartCleanup();
    if (mediaJobManager()) mediaJobManager()->clearAll();

    emit appendToConsole(tr("[Backend] Projekt erfolgreich zurückgesetzt."));
}

bool Backend::validateDiscIndexVsTitle(int discIndex, const QString &title) {
    int expectedVol = discIndex + 1;
    QRegularExpression volRegex("(?:VOL|DISC|PART|CD|TEIL)[\\s_.-]*(\\d+)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch match = volRegex.match(title);

    if (match.hasMatch()) {
        int detectedVol = match.captured(1).toInt();
        if (detectedVol > 0 && detectedVol != expectedVol) {
            emit showAppDialog(
                tr("Konsistenzprüfung"),
                tr("Die eingelegte Disk stimmt nicht mit der erwarteten Volumen-Struktur überein.\n\n"
                   "Erwartet: Disk %1\nErkannt: Disk %2\n\n"
                   "Bitte legen Sie die korrekte Disk ein und klicken Sie auf 'Diskwechsel'.")
                    .arg(expectedVol).arg(detectedVol),
                1,
                true
                );
            return false;
        }
    }
    return true;
}

void Backend::createNewProject() {
    if (m_waechter) m_waechter->resetProjectState();

    MediaJobManager::instance().clearAll();
    MediaJobManager::instance().setDvdName("");

    if (m_waechter) m_waechter->ejectAllDrives();
    if (m_treeManager) m_treeManager->clearTree();
    if (m_episodeTreeManager) m_episodeTreeManager->clearTree();

    if (m_workspaceManager) m_workspaceManager->performSmartCleanup();

    emit appendToConsole(tr("[Backend] Projekt erfolgreich zurückgesetzt (Neues Projekt gestartet)."));
}

// ============================================================
// IM-/EXPORT METHODEN
// ============================================================

void Backend::saveSessionToFile(const QString &filePathOrUrl) {
    QString filePath = filePathOrUrl;
    filePath.remove("file://");

    if (filePath.isEmpty()) {
        QString errMsg = tr("[Backend] Fehler: Der übergebene Dateipfad ist komplett leer!");
        qWarning() << errMsg;
        emit appendToConsole(errMsg);
        return;
    }

    QFile file(filePath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QString xmlData = MediaJobManager::instance().exportStateToXml();

        if (xmlData.trimmed().isEmpty()) {
            qWarning() << "[Backend] Achtung: exportStateToXml() hat einen leeren String zurückgegeben!";
            emit appendToConsole(tr("[Backend] Achtung: Das generierte XML ist komplett leer!"));
        } else {
            emit appendToConsole(tr("[Backend] Generiertes XML für den Export:"));
            emit appendToConsole(xmlData);
        }

        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);
        out << xmlData;
        file.close();

        QString successMsg = tr("[Backend] Session erfolgreich gespeichert unter: %1").arg(filePath);
        emit appendToConsole(successMsg);
    } else {
        QString errMsg = tr("[Backend] Fehler beim Öffnen/Speichern der Session: %1. System meldet: %2")
                             .arg(filePath, file.errorString());
        qWarning() << errMsg;
        emit appendToConsole(errMsg);
    }
}

void Backend::loadSessionFromFile(const QUrl &fileUrl) {
    if (fileUrl.isEmpty()) return;

    QString filePath = fileUrl.toLocalFile();
    QFile file(filePath);

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        QString xmlData = in.readAll();
        file.close();

        bool success = MediaJobManager::instance().importStateFromXml(xmlData);
        if (success) {
            if (m_treeManager) {
                m_treeManager->rebuildFromJobManager();
            }
            if (m_episodeTreeManager) {
                m_episodeTreeManager->rebuildFromJobManager();
            }

            QString loadedTitle = MediaJobManager::instance().dvdName();
            if (!loadedTitle.isEmpty()) {
                emit suggestTitle(loadedTitle);
            }

            emit appendToConsole(tr("[Backend] Session erfolgreich geladen von: %1").arg(filePath));
        } else {
            emit appendToConsole(tr("[Backend] Fehler beim Parsen der XML-Session aus: %1").arg(filePath));
        }
    } else {
        emit appendToConsole(tr("[Backend] Fehler beim Öffnen/Laden der Session: %1").arg(filePath));
    }
}

// ============================================================
// AUTO-RECOVERY LOGIK
// ============================================================

bool Backend::hasRecoverySession() const {
    QString recoveryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/recovery_session.xml";
    return QFile::exists(recoveryPath);
}

void Backend::loadRecoverySession() {
    QString recoveryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/recovery_session.xml";
    if (QFile::exists(recoveryPath)) {
        loadSessionFromFile(QUrl::fromLocalFile(recoveryPath));
    }
}

void Backend::autoSaveSession() {
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString recoveryPath = dataDir + "/recovery_session.xml";

    if (MediaJobManager::instance().discs().isEmpty()) {
        if (QFile::exists(recoveryPath)) {
            QFile::remove(recoveryPath);
        }
        return;
    }

    QFile file(recoveryPath);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QString xmlData = MediaJobManager::instance().exportStateToXml();
        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);
        out << xmlData;
        file.close();
    }
}

void Backend::checkAndPromptRecovery() {
    if (hasRecoverySession()) {
        if (m_messageBoxHandler) {
            m_messageBoxHandler->enqueueDialog(
                tr("Wiederherstellung"),
                tr("Es wurde eine ungespeicherte Sitzung vom letzten Mal gefunden.\n\n"
                   "Möchten Sie diese jetzt wiederherstellen?"),
                1,
                true,
                DialogAction::RecoverySession
                );
        }
    }
}

void Backend::discardRecoverySession() {
    QString recoveryPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/recovery_session.xml";
    if (QFile::exists(recoveryPath)) {
        QFile::remove(recoveryPath);
    }
}

// ============================================================
// STREAMS & FILTER DELEGATION (FASSADEN-METHODEN)
// ============================================================

QAbstractItemModel* Backend::streamModel() const {
    return m_streamManager;
}

void Backend::selectStreamForFilters(int index) {
    if (m_streamManager && m_filterManager) {
        m_streamManager->setActiveStreamIndex(index);
        MediaStreamData *selectedStream = m_streamManager->getStream(index);
        m_filterManager->setActiveStream(selectedStream);
    }
}

void Backend::prepareFilterOptionsForActiveStream() {
    if (m_filterManager) {
        m_filterManager->prepareOptions();
    }
}

void Backend::removeSelectedFilter() {
    if (m_filterManager && m_filterManager->selectedFilterIndex() >= 0) {
        m_filterManager->removeFilter(m_filterManager->selectedFilterIndex());
    }
}

void Backend::addFilterToActiveStream(const QString &filterId) {
    if (m_filterManager && !filterId.trimmed().isEmpty()) {
        m_filterManager->addFilter(filterId);
    }
}

void Backend::selectStreamForCodec(int index) {
    if (m_streamManager) {
        m_streamManager->setActiveStreamIndex(index);
    }
}

MediaJobManager* Backend::mediaJobManager() const {
    return &MediaJobManager::instance();
}

void Backend::addCurrentSelectionToProject(const QString &customTitle) {
    QString projectName = customTitle.trimmed();

    if (projectName.isEmpty() && m_metadataManager) {
        QVariantMap details = m_metadataManager->activeMetadataDetails();
        if (details.contains("Titel")) {
            projectName = details.value("Titel").toString().trimmed();
        }
    }

    if (projectName.isEmpty()) {
        projectName = mediaJobManager()->dvdName().trimmed();
    }
    if (projectName.isEmpty()) {
        projectName = tr("Unbenanntes_Medium");
    }

    if (m_workspaceManager) {
        try {
            m_workspaceManager->prepareProjectWorkspace(projectName);
        } catch (const CriticalHDDException &e) {
            emit showAppDialog(tr("Festplatten-Fehler"), QString::fromUtf8(e.what()), 2, false);
            return;
        }
    }

    if (m_waechter) {
        m_waechter->startRip(projectName, m_targetPath);
    }
}