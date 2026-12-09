#pragma once

#include <QString>
#include <QDir>
#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QScopedPointer>
#include "exceptions/CriticalHDDException.h"

class MediaJobManager;

/**
 * @class WorkspaceManager
 * @brief Verwaltet das lokale Arbeitsverzeichnis, die Projektstruktur, Wiederherstellungszustände und das zentrale Logging.
 */
class WorkspaceManager : public QObject {
    Q_OBJECT
public:
    /**
     * @brief Singleton-Instanz abrufen.
     */
    static WorkspaceManager& instance();

    // Singleton: Keine Kopien oder Zuweisungen erlauben
    WorkspaceManager(const WorkspaceManager&) = delete;
    WorkspaceManager& operator=(const WorkspaceManager&) = delete;

    /**
     * @brief Setzt den MediaJobManager nachträglich (falls das Singleton ohne ihn initialisiert wurde).
     */
    void setJobManager(MediaJobManager *jobManager);

    /**
     * @brief Bereitet das übergeordnete Projekt-Arbeitsverzeichnis basierend auf dem Projekttitel vor.
     * @param projectName Der Name des Projekts (z. B. Film- oder Serientitel).
     * @return Den absoluten Pfad zum erstellten Projektordner.
     */
    QString prepareProjectWorkspace(const QString &projectName);

    /**
     * @brief Setzt und validiert den Zielbasis-Pfad für neue Projekte.
     * @param path Absoluter Zielpfad. Leerer Pfad setzt auf den Basis-Workspace zurück.
     * @return true, wenn der Pfad verwendbar ist.
     */
    Q_INVOKABLE bool setTargetBasePath(const QString &path);

    /**
     * @brief Gibt den aktuell verwendeten Zielbasis-Pfad zurück.
     */
    Q_INVOKABLE QString getTargetBasePath() const;

    /**
     * @brief Prüft, ob ein Zielpfad für Projekte verwendbar ist.
     */
    Q_INVOKABLE bool isTargetBasePathValid(const QString &path) const;

    /**
     * @brief Bereitet ein untergeordnetes Disc-Verzeichnis (z. B. Disc_1) im aktuellen Projektordner vor.
     * @param discIdentifier Bezeichner für die Disc (z. B. "Disc_1").
     * @return Den absoluten Pfad zum erstellten Disc-Ordner.
     */
    QString prepareDiscWorkspace(const QString &discIdentifier);

    /**
     * @brief Gibt den Basis-Workspace-Pfad zurück.
     * @return Absoluter Pfad des Basisverzeichnisses.
     */
    Q_INVOKABLE QString getBaseWorkspacePath() const;

    /**
     * @brief Gibt den Pfad des aktuell aktiven Projekt-Arbeitsverzeichnisses zurück.
     * @return Absoluter Pfad des aktuellen Projektordners.
     */
    Q_INVOKABLE QString getCurrentProjectWorkspacePath() const;

    /**
     * @brief Speichert den aktuellen Zustand als Auto-Recovery-Datei ab.
     */
    void saveAutoRecoveryState();

    /**
     * @brief Lädt einen vorhandenen Auto-Recovery-Zustand.
     * @return true bei Erfolg, ansonsten false.
     */
    bool loadAutoRecoveryState();

    /**
     * @brief Exportiert das Projekt in eine angegebene XML-Datei.
     * @param filePath Zielpfad der Export-Datei.
     * @return true bei Erfolg, ansonsten false.
     */
    bool exportProjectToFile(const QString &filePath);

    /**
     * @brief Importiert ein Projekt aus einer XML-Datei.
     * @param filePath Quellpfad der Projektdatei.
     * @return true bei Erfolg, ansonsten false.
     */
    bool importProjectFromFile(const QString &filePath);

    /**
     * @brief Führt eine intelligente Bereinigung des Arbeitsverzeichnisses durch, wenn alle Jobs erledigt sind.
     */
    void performSmartCleanup();

    // ==========================================
    // ZENTRALES LOGGING-SYSTEM
    // ==========================================

    /**
     * @brief Öffnet pro Lauf eine neue Log-Datei im aktuellen Film-/Projekt-Arbeitsverzeichnis: %Klasse%_%timestamp%.log
     * @param className Name der Klasse, die loggt (wird für den Dateinamen verwendet).
     * @return Zeiger auf einen QTextStream, in den geschrieben werden kann (nullptr, falls Log-Level auf Aus steht).
     */
    QTextStream* beginRunLog(const QString &className);

    /**
     * @brief Schließt den aktuellen Log-Lauf und gibt die Ressource frei.
     */
    void endRunLog();

    /**
     * @brief Gibt den aktuell aktiven Log-Stream zurück.
     */
    QTextStream* logStream();

    /**
     * @brief Liest das eingestellte Log-Level aus dem SettingsManager ("gen" / "log_level").
     */
    int getSettingsLogLevel() const;

private:
    explicit WorkspaceManager(QObject *parent = nullptr);
    ~WorkspaceManager() override;

    QString m_baseWorkspacePath;           ///< Pfad zum Haupt-Workspace-Verzeichnis
    QString m_targetBasePath;              ///< Optionaler Zielbasis-Pfad aus der Oberfläche
    QString m_currentProjectRootPath;      ///< Basis, in der der aktuelle Projektordner liegt
    QString m_currentProjectWorkspacePath; ///< Pfad zum aktuellen Projekt-Unterordner
    MediaJobManager *m_jobManager;         ///< Referenz auf den Job-Manager

    // Logging-Mitglieder
    QScopedPointer<QFile> m_logFile;
    QScopedPointer<QTextStream> m_logStream;

    QString getRecoveryFilePath() const;
    QString validatedCurrentProjectPath() const;
    bool isPathInsideBaseWorkspace(const QString &path) const;
    bool isPathInsideRoot(const QString &path, const QString &rootPath) const;
    QString effectiveTargetBasePath() const;
    void removeDirectoryRecursive(const QDir &dir);
};