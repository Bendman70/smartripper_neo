#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include "DvdReader.h"
#include "DvdAnalyzer.h"

/**
 * @class DriveManager
 * @brief Verwaltet ein einzelnes physisches oder virtuelles DVD-Laufwerk sowie Abbilder.
 *
 * Der DriveManager überwacht kontinuierlich den Medienstatus, stößt das Einlesen über
 * den DvdReader an, führt eine einmalige und persistente Analyse über den fest zugewiesenen
 * DvdAnalyzer aus und stellt alle Struktur- und Modusdaten für die übergeordneten Klassen bereit.
 */
class DriveManager : public QObject {
    Q_OBJECT
    /// Zeiger auf den zugehörigen DVD-Reader zum Auslesen der IFO-Strukturen[cite: 5]
    Q_PROPERTY(DvdReader* dvdReader READ dvdReader CONSTANT)
    /// Aktueller Einhängepunkt (MountPoint) des Laufwerks im Betriebssystem[cite: 5]
    Q_PROPERTY(QString mountPoint READ getSystemMountPoint NOTIFY mediaChanged)
    /// Physischer Gerätepfad des Laufwerks (z. B. /dev/sr0)[cite: 5]
    Q_PROPERTY(QString physicalDevicePath READ getPhysicalDrivePath NOTIFY mediaChanged)
    /// Erkannter Titel der eingelegten DVD[cite: 5]
    Q_PROPERTY(QString dvdTitle READ dvdTitle NOTIFY mediaChanged)
    /// Logischer Index der Disc in einer Multi-Disc-Serie[cite: 5]
    Q_PROPERTY(int discIndex READ discIndex WRITE setDiscIndex NOTIFY discIndexChanged)

public:
    /**
     * @brief Konstruktor für den DriveManager.
     * @param devicePath Der physische Gerätepfad (z. B. /dev/sr0).[cite: 5]
     * @param parent Eltern-QObject.[cite: 5]
     */
    explicit DriveManager(const QString &devicePath = QString(), QObject *parent = nullptr);

    /// Standard-Destruktor[cite: 5]
    ~DriveManager() override = default;

    DriveManager(const DriveManager&) = delete;
    DriveManager& operator=(const DriveManager&) = delete;

    /** @brief Gibt den zugeordneten DvdReader zurück.[cite: 5] */
    DvdReader* dvdReader() const { return m_dvdReader; }

    /** @brief Gibt die feste DvdAnalyzer-Instanz dieses Laufwerks zurück. */
    DvdAnalyzer* dvdAnalyzer() { return &m_analyzer; }

    /** @brief Liefert den durch die Analyse ermittelten Betriebsmodus der Disc. */
    DvdAnalyzer::OperationMode detectedMode() const { return m_detectedMode; }

    /** @brief Liefert den Serientyp (0 = Keine Serie, 1 = Typ 1 separate PGCs, 2 = Typ 2 kapitelbasiert). */
    int seriesType() const { return m_seriesType; }

    /** @brief Liefert die vom Analyzer ermittelten Ziel-Features für den Rip-Prozess. */
    QList<DvdAnalyzer::MainFeature> targetFeatures() const { return m_targetFeatures; }

    /**
     * @brief Wirft das Medium aus dem Laufwerk aus.[cite: 5]
     * @return true bei Erfolg, ansonsten false.[cite: 5]
     */
    Q_INVOKABLE bool ejectDisk();

    /**
     * @brief Ermittelt den aktuellen System-Mountpunkt.[cite: 5]
     * @param devicePath Optionaler Gerätepfad.[cite: 5]
     */
    Q_INVOKABLE QString getSystemMountPoint(const QString &devicePath = QString()) const;

    /** @brief Liefert den physischen Gerätepfad.[cite: 5] */
    Q_INVOKABLE QString getPhysicalDrivePath() const;

    /** @brief Setzt den physischen Gerätepfad.[cite: 5] */
    Q_INVOKABLE void setPhysicalDevicePath(const QString &path);

    /** @brief Liefert den DVD-Titel über den Reader.[cite: 5] */
    Q_INVOKABLE QString dvdTitle() const { return m_dvdReader ? m_dvdReader->getDvdTitle() : QString(); }

    /** @brief Liefert den vollständigen DVD-Pfad (Gerät oder Mountpunkt).[cite: 5] */
    Q_INVOKABLE QString dvdPath() const;

    /** @brief Lädt das Medium im Laufwerk neu.[cite: 5] */
    Q_INVOKABLE void reloadDvd();

    /** @brief Prüft, ob das Laufwerk bereit zum Auslesen ist.[cite: 5] */
    bool isReadyToRumble() const { return m_readyToRumble; }

    /** @brief Setzt den Bereitschaftsstatus des Laufwerks.[cite: 5] */
    void setReadyToRumble(bool ready) {
        if (m_readyToRumble != ready) {
            m_readyToRumble = ready;
            if (!m_readyToRumble) {
                setDiscIndex(-1);
            }
            emit mediaChanged();
        }
    }

    /** @brief Liefert den aktuellen Disc-Index.[cite: 5] */
    int discIndex() const { return m_discIndex; }

    /** @brief Setzt den Disc-Index.[cite: 5] */
    Q_INVOKABLE void setDiscIndex(int index);

    /** @brief Leitet den Disc-Index automatisch aus dem Titel ab.[cite: 5] */
    void detectIndexFromTitle(const QString &title);

signals:
    /// Signalisiert Änderungen am Medium oder Status.[cite: 5]
    void mediaChanged();
    /// Signalisiert Änderungen am Disc-Index.[cite: 5]
    void discIndexChanged();
    /// Signalisiert, dass die DVD erfolgreich geparst wurde.[cite: 5]
    void dvdParsed(const QString &title, const QVector<TitleItem> &titles);

private:
    /// Setzt die Hardware-Zustände des Laufwerks zurück.[cite: 5]
    void resetDriveHardware();

    /**
     * @brief Führt die einmalige Analyse der geparsten Titel aus und speichert die Ergebnisse.
     * @param titles Liste der eingelesenen DVD-Titel.
     */
    void runAnalysis(const QVector<TitleItem> &titles);

    DvdReader *m_dvdReader = nullptr; ///< Zugeordneter DVD-Reader[cite: 5]
    DvdAnalyzer m_analyzer;           ///< Feste Analyzer-Instanz für dieses Laufwerk
    QString m_physicalDevicePath;     ///< Physikalischer Pfad[cite: 5]
    QString m_lastMountPoint;         ///< Letzter bekannter Mountpunkt[cite: 5]
    QTimer *m_pollTimer = nullptr;    ///< Polling-Timer zur Laufwerksüberwachung[cite: 5]
    bool m_readyToRumble = false;     ///< Bereit-Status[cite: 5]
    int m_discIndex = -1;             ///< Disk-Index[cite: 5]
    bool m_parseAttempted = false;    ///< Flag für erfolgten Einleseversuch[cite: 5]

    DvdAnalyzer::OperationMode m_detectedMode = DvdAnalyzer::ModeMovie; ///< Ermittelter Betriebsmodus
    int m_seriesType = 0;                                               ///< Ermittelter Serientyp (0, 1 oder 2)
    QList<DvdAnalyzer::MainFeature> m_targetFeatures;                   ///< Ermittelte Ziel-Features für den Rip
};