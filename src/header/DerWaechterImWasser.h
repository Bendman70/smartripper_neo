#pragma once

#include <QObject>
#include <QVector>
#include <QString>
#include "DriveManager.h"
#include "../cpp/metadata/MetadataAggregator.h"
#include "WorkspaceManager.h"
#include "RipManager.h"
#include "DialogAction.h"

/**
 * @class DerWaechterImWasser
 * @brief Koordiniert alle Laufwerke, überwacht den Betriebsmodus und prüft die
 * Konsistenz sowie lückenlose Reihenfolge der eingelegten DVDs.
 */
class DerWaechterImWasser : public QObject {
    Q_OBJECT
    /// Liste aller registrierten Laufwerke
    Q_PROPERTY(QVector<DriveManager*> drives READ getDrives NOTIFY drivesChanged)
    /// Liste aller aktiven, bereiten Laufwerke
    Q_PROPERTY(QVector<DriveManager*> activeDrives READ getActiveDrives NOTIFY activeDrivesChanged)
    /// Gibt an, ob die Sequenz der Discs konsistent und gültig ist
    Q_PROPERTY(bool discsSequenceValid READ discsSequenceValid NOTIFY discsSequenceValidChanged)
    /// Aktueller globaler Betriebsmodus (0 = Movie, 1 = Serie)
    Q_PROPERTY(int operationMode READ operationMode WRITE setOperationMode NOTIFY operationModeChanged)
    /// Gibt an, ob der Betriebsmodus durch einen laufenden Rip gesperrt ist
    Q_PROPERTY(bool modeLocked READ modeLocked NOTIFY modeLockedChanged)
    /// Liste der aktiven Rip-Manager für den Export
    Q_PROPERTY(QVector<RipManager*> activeRipManagers READ activeRipManagers NOTIFY activeRipManagersChanged)

public:
    /**
     * @brief Konstruktor für den Wächter.
     * @param workspaceManager Workspace-Verwalter für Verzeichnisse
     * @param parent QObject Elternobjekt
     */
    explicit DerWaechterImWasser(WorkspaceManager *workspaceManager, QObject *parent = nullptr);

    /// Standard-Destruktor
    ~DerWaechterImWasser() override;

    /** @brief Durchsucht das System nach verfügbaren DVD-Laufwerken. */
    void scanSystemForDrives();

    /** @brief Validiert und konsolidiert die eingelegten Discs. */
    bool validateAndConsolidateDiscs(int &outStartingIndex, bool projectHasExistingDiscs);

    /** @brief Startet den sequenziellen Einlege-Workflow. */
    void startSequentialWorkflow(int totalDiscsExpected);

    /** @brief Benachrichtigt den Wächter über eine verarbeitete Disc. */
    void notifyDiskProcessed(int finishedDiscIndex);

    /** @brief Gibt alle Laufwerke zurück. */
    QVector<DriveManager*> getDrives() const { return m_drives; }

    /** @brief Gibt alle aktiven Laufwerke zurück. */
    QVector<DriveManager*> getActiveDrives() const;

    /** @brief Prüft die Gültigkeit der Disc-Reihenfolge. */
    bool discsSequenceValid() const;

    /** @brief Gibt den aktuellen Betriebsmodus zurück. */
    int operationMode() const { return m_operationMode; }

    /** @brief Setzt den Betriebsmodus. */
    void setOperationMode(int mode);

    /** @brief Gibt zurück, ob der Modus gesperrt ist. */
    bool modeLocked() const { return m_modeLocked; }

    /** @brief Gibt die aktiven Rip-Manager zurück. */
    QVector<RipManager*> activeRipManagers() const { return m_activeRipManagers; }

    /** @brief Setzt den Session-Zustand und Serientyp bei Dialog-Ablehnung zurück. */
    void resetSeriesTyp() {
        m_seriesTyp = 0;
        m_seriesDetectedInSession = false;
        m_seriesDialogAlreadyRequested = false;
    }

    /** @brief Prüft das Optimierungspotenzial bei 2 bis 4 Laufwerken und schlägt ggf. einen Tausch vor */
    void checkDriveOptimizationPotential();

    /** @brief Setzt den Status (Locks, Flags) für ein neues Projekt komplett zurück. */
    void resetProjectState();

    MetadataAggregator* aggregator() const { return m_metadataAggregator; }

    /** @brief Nimmt die Antwort des Serien-Dialogs entgegen und startet danach ggf. die Suche. */
    Q_INVOKABLE void confirmModeChange(bool accepted);

    /** @brief Startet den Rip-Prozess für alle aktiven Laufwerke. */
    Q_INVOKABLE void startRip(const QString &projectName = QString(), const QString &targetBasePath = QString());

    /** @brief Wirft alle Laufwerksladen aus. */
    Q_INVOKABLE void ejectAllDrives();
    /**
     * @brief Bestätigt oder verwirft den Vorschlag zur Laufwerks-Optimierung.
     * @param accepted True bei Klick auf OK (wirft Laufwerke aus), ansonsten false.
     */
    Q_INVOKABLE void confirmDriveOptimization(bool accepted);



signals:
    /// Signalisiert einen Validierungsfehler
    void validationFailed(const QString &title, const QString &message);
    /// Fordert eine GUI-Meldung an
    void requestGuiPrompt(const QString &message);
    /// Signalisiert, dass alle Discs bereit für den Import sind
    void allDiscsReadyForImport();
    /// Fordert einen App-Dialog zur Bestätigung an
    void showAppMessageDialogRequest(const QString &title, const QString &message, bool okVisible, const QString &cancelText, DialogAction actionType);
    /// Laufwerksliste hat sich geändert
    void drivesChanged();
    /// Aktive Laufwerke haben sich geändert
    void activeDrivesChanged();
    /// Sequenzvalidität hat sich geändert
    void discsSequenceValidChanged();
    /// Betriebsmodus hat sich geändert
    void operationModeChanged();
    /// Modus-Sperre hat sich geändert
    void modeLockedChanged();
    /// Aktive Rip-Manager haben sich geändert
    void activeRipManagersChanged();
    /// Eine Disc wurde erfolgreich importiert
    void discSuccessfullyImported(int discIndex);


private:
    /// Stoppt und entfernt alle aktiven Rip-Worker koordiniert
    void stopAllRipManagers();
    /// Aktualisiert die Liste der aktiven Laufwerke
    void updateActiveDrives();
    /// Hilfsmethode zum Ermitteln der besten gemessenen Geschwindigkeit eines Laufwerks aus den Settings
    double getBestDriveSpeed(DriveManager *drive) const;

    /**
     * @brief Verarbeitet das Parsen und Auslesen der Analyseergebnisse eines bestimmten DriveManagers.
     * @param drive Zeiger auf den DriveManager der geparsten Disc
     * @param title DVD-Titel
     * @param titles Liste der geparsten Titel
     */
    void handleDvdParsed(DriveManager *drive, const QString &title);

    /// Prüft beim Einlegen, ob ein Laufwerkstausch die Rip-Zeit optimieren kann
    void checkOptimalDrivePlacement();
    void triggerMetadataSearchIfNeeded();

    bool m_metadataSearchTriggered = false; ///< Stellt sicher, dass pro Projekt nur 1x gesucht wird
    QString m_pendingMetadataTitle;         ///< Merkt sich den DVD-Namen bis der Such-Trigger feuert
    QVector<DriveManager*> m_drives;        ///< Alle registrierten Laufwerke
    QVector<DriveManager*> m_activeDrives;  ///< Bereite und aktive Laufwerke
    QVector<RipManager*> m_activeRipManagers; ///< Aktive Rip-Instanzen
    bool m_discsSequenceValid = false;      ///< Status der Sequenzprüfung
    MetadataAggregator *m_metadataAggregator = nullptr; ///< Aggregator für Metadaten
    WorkspaceManager *m_workspaceManager = nullptr;     ///< Workspace-Manager

    int m_operationMode = 0;                ///< Betriebsmodus (0 = Movie, 1 = Serie)
    bool m_modeLocked = false;              ///< Sperre nach erstem Rip
    bool m_sequentialModeActive = false;    ///< Sequenzieller Modus aktiv
    int m_sequentialExpectedDisc = 1;       ///< Erwartete Disc im sequenziellen Modus
    int m_sequentialTotalDiscs = 0;         ///< Gesamtzahl erwarteter Discs
    bool m_seriesDetectedInSession = false; ///< Flag für Seriensuche in Session
    bool m_seriesDialogAlreadyRequested = false; ///< Flag gegen mehrfaches Dialog-Öffnen
    int m_seriesTyp = 0;                    ///< Ermittelter Serientyp (0, 1 oder 2)
    bool m_optimizationTipShown = false;    ///< Verhindert mehrfaches Anzeigen des Tipps in derselben Session
};