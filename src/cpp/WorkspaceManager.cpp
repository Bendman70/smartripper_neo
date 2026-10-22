#include "WorkspaceManager.h"
#include "MediaJobManager.h"
#include "SettingsManager.h"
#include <QStandardPaths>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QDir>
#include <QDateTime>

WorkspaceManager& WorkspaceManager::instance() {
    static WorkspaceManager s_instance;
    return s_instance;
}

WorkspaceManager::WorkspaceManager(QObject *parent)
    : QObject(parent), m_jobManager(nullptr)
{
    // 1. Hole den work_path über die getSetting-Methode des SettingsManagers
    QVariant workPathVar = SettingsManager::instance()->getSetting("gen", "work_path");
    QString customWorkPath = workPathVar.isValid() ? workPathVar.toString().trimmed() : QString();

    qDebug() << qPrintable(tr("[WorkspaceManager] Basis-Arbeitsverzeichnis aus Settings: %1").arg(customWorkPath));

    if (!customWorkPath.isEmpty()) {
        m_baseWorkspacePath = customWorkPath;
    } else {
        QString moviesDir = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (moviesDir.isEmpty()) {
            moviesDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        }
        QDir dir(moviesDir);
        m_baseWorkspacePath = dir.filePath("SmartRipperNeo");
    }

    m_currentProjectWorkspacePath = m_baseWorkspacePath; // Initialer Fallback

    QDir dir(m_baseWorkspacePath);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            throw CriticalHDDException(tr("Konnte das Basis-Arbeitsverzeichnis nicht erstellen: %1")
                                           .arg(m_baseWorkspacePath).toStdString());
        }
    }

    qDebug() << qPrintable(tr("[WorkspaceManager] Basis-Arbeitsverzeichnis initialisiert: %1").arg(m_baseWorkspacePath));
}

WorkspaceManager::~WorkspaceManager() {
    endRunLog();
}

void WorkspaceManager::setJobManager(MediaJobManager *jobManager) {
    m_jobManager = jobManager;
}

QString WorkspaceManager::getBaseWorkspacePath() const {
    return m_baseWorkspacePath;
}

QString WorkspaceManager::getCurrentProjectWorkspacePath() const {
    return m_currentProjectWorkspacePath;
}

QString WorkspaceManager::prepareProjectWorkspace(const QString &projectName) {
    QString safeName = projectName;
    if (safeName.trimmed().isEmpty()) {
        safeName = tr("Unbenanntes_Projekt");
    }
    safeName.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));

    QDir baseDir(m_baseWorkspacePath);
    m_currentProjectWorkspacePath = baseDir.filePath(safeName);
    QDir dir(m_currentProjectWorkspacePath);

    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            throw CriticalHDDException(tr("Konnte das Projekt-Arbeitsverzeichnis nicht erstellen: %1")
                                           .arg(m_currentProjectWorkspacePath).toStdString());
        }
    }

    qDebug() << qPrintable(tr("[WorkspaceManager] Projekt-Arbeitsverzeichnis vorbereitet: %1").arg(m_currentProjectWorkspacePath));
    return m_currentProjectWorkspacePath;
}

QString WorkspaceManager::prepareDiscWorkspace(const QString &discIdentifier) {
    QString safeDiscName = discIdentifier;
    safeDiscName.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));

    QDir projectDir(m_currentProjectWorkspacePath);
    QString path = projectDir.filePath(safeDiscName);
    QDir dir(path);

    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            throw CriticalHDDException(tr("Konnte das Disc-Arbeitsverzeichnis nicht erstellen: %1")
                                           .arg(path).toStdString());
        }
    }

    qDebug() << qPrintable(tr("[WorkspaceManager] Disc-Arbeitsverzeichnis vorbereitet: %1").arg(path));
    return path;
}

void WorkspaceManager::removeDirectoryRecursive(const QDir &dir) {
    if (!dir.exists()) return;

    QFileInfoList list = dir.entryInfoList(QDir::NoDotAndDotDot | QDir::Dirs | QDir::Files);
    for (const QFileInfo &info : list) {
        if (info.isDir()) {
            removeDirectoryRecursive(QDir(info.absoluteFilePath()));
        } else {
            QFile file(info.absoluteFilePath());
            if (!file.remove()) {
                qWarning() << qPrintable(tr("[WorkspaceManager] Konnte Datei nicht löschen: %1").arg(info.absoluteFilePath()));
            }
        }
    }

    QString dirPath = dir.absolutePath();
    if (!dir.rmdir(dirPath)) {
        qWarning() << qPrintable(tr("[WorkspaceManager] Konnte Verzeichnis nicht entfernen: %1").arg(dirPath));
    }
}

void WorkspaceManager::performSmartCleanup() {
    if (!m_jobManager) return;

    if (m_jobManager->allJobsDone()) {
        qDebug() << qPrintable(tr("[WorkspaceManager] Alle Jobs erledigt. Führe vollständiges Cleanup durch..."));

        QDir baseDir(m_baseWorkspacePath);
        if (baseDir.exists()) {
            QFileInfoList list = baseDir.entryInfoList(QDir::NoDotAndDotDot | QDir::Dirs | QDir::Files);
            for (const QFileInfo &info : list) {
                if (info.isDir()) {
                    removeDirectoryRecursive(QDir(info.absoluteFilePath()));
                } else {
                    QFile::remove(info.absoluteFilePath());
                }
            }
        }
    } else {
        qDebug() << qPrintable(tr("[WorkspaceManager] Nicht alle Jobs abgeschlossen. Workspace bleibt erhalten, schreibe Recovery-State..."));
        saveAutoRecoveryState();
    }
}

QString WorkspaceManager::getRecoveryFilePath() const {
    QDir baseDir(m_baseWorkspacePath);
    return baseDir.filePath("autorecovery.xml");
}

void WorkspaceManager::saveAutoRecoveryState() {
    if (!m_jobManager) return;

    QString xmlContent = m_jobManager->exportStateToXml();
    QFile file(getRecoveryFilePath());

    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << xmlContent;
        file.close();
        qDebug() << qPrintable(tr("[WorkspaceManager] Auto-Recovery-Zustand erfolgreich gespeichert."));
    } else {
        qWarning() << qPrintable(tr("[WorkspaceManager] Fehler beim Speichern des Auto-Recovery-Zustands."));
    }
}

bool WorkspaceManager::loadAutoRecoveryState() {
    if (!m_jobManager) return false;

    QString filePath = getRecoveryFilePath();
    QFile file(filePath);

    if (!file.exists()) return false;

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString xmlContent = file.readAll();
        file.close();

        bool success = m_jobManager->importStateFromXml(xmlContent);
        if (success) {
            qDebug() << qPrintable(tr("[WorkspaceManager] Auto-Recovery-Zustand erfolgreich geladen."));
        }
        return success;
    }

    return false;
}

bool WorkspaceManager::exportProjectToFile(const QString &filePath) {
    if (!m_jobManager) return false;

    QString xmlContent = m_jobManager->exportStateToXml();
    QFile file(filePath);

    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << xmlContent;
        file.close();
        qDebug() << qPrintable(tr("[WorkspaceManager] Projekt erfolgreich exportiert nach: %1").arg(filePath));
        return true;
    }

    qWarning() << qPrintable(tr("[WorkspaceManager] Konnte Projektdatei zum Schreiben nicht öffnen: %1").arg(filePath));
    return false;
}

bool WorkspaceManager::importProjectFromFile(const QString &filePath) {
    if (!m_jobManager) return false;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << qPrintable(tr("[WorkspaceManager] Konnte Projektdatei zum Lesen nicht öffnen: %1").arg(filePath));
        return false;
    }

    QString xmlContent = file.readAll();
    file.close();

    bool success = m_jobManager->importStateFromXml(xmlContent);
    if (success) {
        qDebug() << qPrintable(tr("[WorkspaceManager] Projekt erfolgreich importiert von: %1").arg(filePath));
    }
    return success;
}

// ==========================================
// ZENTRALES LOGGING (IMPLEMENTIERUNG)
// ==========================================

int WorkspaceManager::getSettingsLogLevel() const {
    QVariant val = SettingsManager::instance()->getSetting("gen", "log_level");
    return val.isValid() ? val.toInt() : 0;
}

QTextStream* WorkspaceManager::beginRunLog(const QString &className) {
    endRunLog(); // Vorherigen Run sauber abschließen

    if (getSettingsLogLevel() <= 0) {
        return nullptr; // Logging ist deaktiviert
    }

    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
    QString fileName = QString("%1_%2.log").arg(className).arg(timestamp);

    // Sicherstellen, dass das aktuelle Projektverzeichnis existiert
    QDir projectDir(m_currentProjectWorkspacePath);
    if (!projectDir.exists()) {
        projectDir.mkpath(".");
    }

    // Log-Datei wird direkt im Projekt-Arbeitsverzeichnis des Films abgelegt
    QString filePath = projectDir.filePath(fileName);

    m_logFile.reset(new QFile(filePath));
    if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_logStream.reset(new QTextStream(m_logFile.data()));
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        m_logStream->setCodec("UTF-8");
#else
        m_logStream->setEncoding(QStringConverter::Utf8);
#endif

        *m_logStream << "=== LOG START [" << className << "] "
                     << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz")
                     << " ===" << "\n";
        m_logStream->flush();
        return m_logStream.data();
    }

    return nullptr;
}

void WorkspaceManager::endRunLog() {
    if (m_logStream && m_logFile && m_logFile->isOpen()) {
        *m_logStream << "=== LOG END ===" << "\n";
        m_logStream->flush();
    }
    m_logStream.reset();
    m_logFile.reset();
}

QTextStream* WorkspaceManager::logStream() {
    return m_logStream.data();
}