#include <QDebug>
#include <QNetworkInformation>
#include <QRegularExpression>
#include <QFile>
#include <QTextStream>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>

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
    m_systemIntegration.reset(SystemIntegration::createInstance(this));
    m_systemIntegration->suppressAutoPlay();

    if (QNetworkInformation::loadDefaultBackend()) {
        connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged,
                this, &Backend::onlineChanged);
    }

    // ============================================================
    // 2. MANAGER & WÄCHTER INITIALISIERUNG
    // ============================================================
    m_workspaceManager = &WorkspaceManager::instance();
    m_waechter = new DerWaechterImWasser(m_workspaceManager, this);

    connect(m_waechter, &DerWaechterImWasser::drivesChanged, this, &Backend::drivesChanged);

    m_treeManager = new TreeManager(this);
    m_episodeTreeManager = new EpisodeTreeManager(this);
    m_streamManager = new StreamManager(this);
    m_filterManager = new FilterManager(this);
    m_codecManager = new CodecManager(this);
    m_messageBoxHandler = new AppMessageBoxHandler(this);

    // Initialisierung der neuen Manager
    m_strukturmanager = new Strukturmanager(m_treeManager, m_episodeTreeManager, this);
    m_metadataManager = new MetadataManager(m_waechter->aggregator(), this);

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
        Q_UNUSED(discIndex);

        auto *activeDisc = MediaJobManager::instance().activeDisc();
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
}

Backend::~Backend(){
    if (m_systemIntegration) {
        m_systemIntegration->restoreAutoPlay();
    }
}

void Backend::handleDialogResponse(bool accepted) {
    if (m_messageBoxHandler) {
        m_messageBoxHandler->handleResponse(accepted);
    }
}

void Backend::prepareCodecOptionsForActiveStream() {
    // Vorbereitet für den CodecManager
}

int Backend::operationMode() const {
    return m_operationMode;
}

void Backend::setOperationMode(int mode) {
    if (m_operationMode != mode) {
        m_operationMode = mode;
        if (m_waechter) {
            m_waechter->setOperationMode(mode);
        }
        emit operationModeChanged();
    }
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
        m_waechter->startRip();
    }
}

void Backend::clearProject(bool resetSettings) {
    Q_UNUSED(resetSettings);
    m_discIndex = 0;

    if (m_workspaceManager) m_workspaceManager->performSmartCleanup();
    if (mediaJobManager()) mediaJobManager()->clearAll();
    if (m_waechter) m_waechter->resetProjectState();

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
    MediaJobManager::instance().clearAll();
    MediaJobManager::instance().setDvdName("");

    if (m_waechter) m_waechter->ejectAllDrives();
    if (m_treeManager) m_treeManager->clearTree();
    if (m_episodeTreeManager) m_episodeTreeManager->clearTree();

    if (m_workspaceManager) m_workspaceManager->performSmartCleanup();
    if (m_waechter) m_waechter->resetProjectState();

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
    if (m_filterManager) {
        m_filterManager->removeFilter(0);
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
        m_waechter->startRip(projectName);
    }
}