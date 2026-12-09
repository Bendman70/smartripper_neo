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
#include <QUrl>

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

    m_baseWorkspacePath = QDir(m_baseWorkspacePath).absolutePath();

    QDir dir(m_baseWorkspacePath);
    if (!dir.exists()) {
        if (!dir.mkpath(".")) {
            throw CriticalHDDException(tr("Konnte das Basis-Arbeitsverzeichnis nicht erstellen: %1")
                                           .arg(m_baseWorkspacePath));
        }
    }

    if (!QFileInfo(m_baseWorkspacePath).isDir()) {
        throw CriticalHDDException(tr("Basis-Arbeitsverzeichnis ist keine Verzeichnis: %1")
                                       .arg(m_baseWorkspacePath));
    }

    const QString canonicalBase = dir.canonicalPath();
    if (!canonicalBase.isEmpty()) {
        m_baseWorkspacePath = canonicalBase;
    }
    m_targetBasePath = m_baseWorkspacePath;
    m_currentProjectRootPath = m_baseWorkspacePath;
    m_currentProjectWorkspacePath = m_baseWorkspacePath;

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

QString WorkspaceManager::effectiveTargetBasePath() const {
    return m_targetBasePath.isEmpty() ? m_baseWorkspacePath : m_targetBasePath;
}

QString WorkspaceManager::getTargetBasePath() const {
    return effectiveTargetBasePath();
}

bool WorkspaceManager::isTargetBasePathValid(const QString &path) const {
    QString candidate = path.trimmed();
    if (candidate.startsWith(QLatin1String("file://"))) {
        candidate = QUrl(candidate).toLocalFile();
    }
    if (candidate.isEmpty()) {
        return false;
    }

    candidate = QDir::cleanPath(QDir::fromNativeSeparators(candidate));
    const QFileInfo candidateInfo(candidate);
    if (!QDir::isAbsolutePath(candidate) || QDir(candidate).isRoot() || candidateInfo.isSymLink()) {
        return false;
    }

    if (candidateInfo.exists()) {
        if (!candidateInfo.isDir()) {
            return false;
        }
    } else if (!QDir().mkpath(candidate)) {
        return false;
    }

    const QString canonical = QDir(candidate).canonicalPath();
    return !canonical.isEmpty() && !QDir(canonical).isRoot();
}

bool WorkspaceManager::setTargetBasePath(const QString &path) {
    if (path.trimmed().isEmpty()) {
        m_targetBasePath = m_baseWorkspacePath;
        return true;
    }

    if (!isTargetBasePathValid(path)) {
        return false;
    }

    QString candidate = path.trimmed();
    if (candidate.startsWith(QLatin1String("file://"))) {
        candidate = QUrl(candidate).toLocalFile();
    }
    candidate = QDir::cleanPath(QDir::fromNativeSeparators(candidate));
    const QString canonical = QDir(candidate).canonicalPath();
    m_targetBasePath = canonical.isEmpty() ? candidate : canonical;
    return true;
}

QString WorkspaceManager::prepareProjectWorkspace(const QString &projectName) {
    QString safeName = projectName.trimmed();
    if (safeName.isEmpty()) {
        safeName = tr("Unbenanntes_Projekt");
    }
    safeName.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));

    if (safeName == QLatin1String(".") || safeName == QLatin1String("..")) {
        throw CriticalHDDException(tr("Ungültiger Projektname: %1").arg(projectName));
    }

    const QString targetRoot = effectiveTargetBasePath();
    QDir baseDir(targetRoot);
    const QString projectPath = QDir::cleanPath(baseDir.filePath(safeName));
    const QString cleanBase = QDir::cleanPath(baseDir.absolutePath());

    if (QFileInfo(projectPath).isSymLink()
        || QDir::cleanPath(QFileInfo(projectPath).absolutePath()) != cleanBase
        || !isPathInsideRoot(projectPath, cleanBase)) {
        throw CriticalHDDException(tr("Projektpfad liegt außerhalb des Ziel-Workspace: %1").arg(projectPath));
    }

    if (QFileInfo::exists(projectPath) && !QFileInfo(projectPath).isDir()) {
        throw CriticalHDDException(tr("Projektpfad ist keine Verzeichnis: %1").arg(projectPath));
    }

    if (!QDir().mkpath(projectPath)) {
        throw CriticalHDDException(tr("Konnte das Projekt-Arbeitsverzeichnis nicht erstellen: %1")
                                       .arg(projectPath));
    }

    m_currentProjectRootPath = cleanBase;
    m_currentProjectWorkspacePath = projectPath;

    qDebug() << qPrintable(tr("[WorkspaceManager] Projekt-Arbeitsverzeichnis vorbereitet: %1").arg(m_currentProjectWorkspacePath));
    return m_currentProjectWorkspacePath;
}

QString WorkspaceManager::prepareDiscWorkspace(const QString &discIdentifier) {
    QString safeDiscName = discIdentifier.trimmed();
    if (safeDiscName.isEmpty()) {
        safeDiscName = tr("Unbenannte_Disc");
    }
    safeDiscName.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|]")), QStringLiteral("_"));

    if (safeDiscName == QLatin1String(".") || safeDiscName == QLatin1String("..")) {
        throw CriticalHDDException(tr("Ungültiger Disc-Bezeichner: %1").arg(discIdentifier));
    }

    const QString projectPath = validatedCurrentProjectPath();
    QDir projectDir(projectPath);
    const QString path = QDir::cleanPath(projectDir.filePath(safeDiscName));

    if (QFileInfo(path).isSymLink()
        || QDir::cleanPath(QFileInfo(path).absolutePath()) != QDir::cleanPath(projectDir.absolutePath())
        || !isPathInsideBaseWorkspace(path)) {
        throw CriticalHDDException(tr("Disc-Pfad liegt außerhalb des Projekt-Workspace: %1").arg(path));
    }

    if (QFileInfo::exists(path) && !QFileInfo(path).isDir()) {
        throw CriticalHDDException(tr("Disc-Pfad ist keine Verzeichnis: %1").arg(path));
    }

    if (!QDir().mkpath(path)) {
        throw CriticalHDDException(tr("Konnte das Disc-Arbeitsverzeichnis nicht erstellen: %1")
                                       .arg(path));
    }

    qDebug() << qPrintable(tr("[WorkspaceManager] Disc-Arbeitsverzeichnis vorbereitet: %1").arg(path));
    return path;
}

bool WorkspaceManager::isPathInsideBaseWorkspace(const QString &path) const {
    return isPathInsideRoot(path, m_baseWorkspacePath);
}

bool WorkspaceManager::isPathInsideRoot(const QString &path, const QString &rootPath) const {
    const QString cleanRoot = QDir::cleanPath(QDir(rootPath).absolutePath());
    const QString cleanPath = QDir::cleanPath(QDir(path).absolutePath());
    return cleanPath == cleanRoot || cleanPath.startsWith(cleanRoot + QLatin1Char('/'));
}

QString WorkspaceManager::validatedCurrentProjectPath() const {
    const QString rootPath = m_currentProjectRootPath.isEmpty() ? m_baseWorkspacePath : m_currentProjectRootPath;
    const QString cleanRoot = QDir::cleanPath(QDir(rootPath).absolutePath());
    const QString projectPath = QDir::cleanPath(QDir(m_currentProjectWorkspacePath).absolutePath());

    if (projectPath.isEmpty() || projectPath == cleanRoot
        || QFileInfo(projectPath).isSymLink()
        || !isPathInsideRoot(projectPath, cleanRoot)
        || QDir::cleanPath(QFileInfo(projectPath).absolutePath()) != cleanRoot) {
        throw CriticalHDDException(tr("Ungültiger oder unsicherer Projektpfad: %1")
                                       .arg(m_currentProjectWorkspacePath));
    }

    return projectPath;
}

void WorkspaceManager::removeDirectoryRecursive(const QDir &dir) {
    const QFileInfo dirInfo(dir.absolutePath());
    if (dirInfo.isSymLink()) {
        QFile::remove(dirInfo.absoluteFilePath());
        return;
    }
    if (!dirInfo.exists() || !dirInfo.isDir()) return;

    const QFileInfoList list = dir.entryInfoList(
        QDir::NoDotAndDotDot | QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoSymLinks);
    for (const QFileInfo &info : list) {
        if (info.isSymLink()) {
            QFile::remove(info.absoluteFilePath());
        } else if (info.isDir()) {
            removeDirectoryRecursive(QDir(info.absoluteFilePath()));
        } else {
            QFile file(info.absoluteFilePath());
            if (!file.remove()) {
                qWarning() << qPrintable(tr("[WorkspaceManager] Konnte Datei nicht löschen: %1").arg(info.absoluteFilePath()));
            }
        }
    }

    const QString dirPath = dir.absolutePath();
    if (!dir.rmdir(dirPath)) {
        qWarning() << qPrintable(tr("[WorkspaceManager] Konnte Verzeichnis nicht entfernen: %1").arg(dirPath));
    }
}

void WorkspaceManager::performSmartCleanup() {
    if (!m_jobManager) return;

    if (!m_jobManager->allJobsDone()) {
        qDebug() << qPrintable(tr("[WorkspaceManager] Nicht alle Jobs abgeschlossen. Workspace bleibt erhalten, schreibe Recovery-State..."));
        saveAutoRecoveryState();
        return;
    }

    QString projectPath;
    try {
        projectPath = validatedCurrentProjectPath();
    } catch (const SmartripperException &e) {
        qWarning() << qPrintable(tr("[WorkspaceManager] Cleanup verweigert: %1").arg(e.qMessage()));
        return;
    }

    const QFileInfo projectInfo(projectPath);
    const QString rootPath = m_currentProjectRootPath.isEmpty() ? m_baseWorkspacePath : m_currentProjectRootPath;
    const QString canonicalBase = QDir(rootPath).canonicalPath();
    const QString canonicalProject = projectInfo.canonicalFilePath();

    if (!projectInfo.exists() || !projectInfo.isDir() || projectInfo.isSymLink()
        || canonicalBase.isEmpty() || canonicalProject.isEmpty()
        || !canonicalProject.startsWith(QDir::cleanPath(canonicalBase) + QLatin1Char('/'))) {
        qWarning() << qPrintable(tr("[WorkspaceManager] Cleanup außerhalb des validierten Projektpfads verweigert: %1").arg(projectPath));
        return;
    }

    qDebug() << qPrintable(tr("[WorkspaceManager] Alle Jobs erledigt. Räume ausschließlich Projektordner ab: %1").arg(projectPath));
    removeDirectoryRecursive(QDir(projectPath));

    if (!QFileInfo::exists(projectPath)) {
        m_currentProjectWorkspacePath = m_baseWorkspacePath;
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