#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include "DriveManager.h"
#include "MediaStreamData.h"
#include "../cpp/metadata/MetadataTypes.h"

/**
 * @brief Repräsentiert einen einzelnen, aus einer DVD-IFO geparsten Job-Eintrag.
 * Dient als leichtgewichtiger Zwischenspeicher (Value Object) für Titel, Chains und Angles,
 * bevor diese als echte Jobs verarbeitet oder im UI angezeigt werden.
 */
struct RipJobItem {
    Q_GADGET
    Q_PROPERTY(int titleIndex MEMBER titleIndex)
    Q_PROPERTY(int chainIndex MEMBER chainIndex)
    Q_PROPERTY(int angleIndex MEMBER angleIndex)
    Q_PROPERTY(QString titleName MEMBER titleName)
    Q_PROPERTY(qint64 estimatedSize MEMBER estimatedSize)
    Q_PROPERTY(bool selectedForRip MEMBER selectedForRip)
    Q_PROPERTY(bool exportedToTs MEMBER exportedToTs)
public:
    int titleIndex;             ///< Index des DVD-Titels (Title Number)
    int chainIndex = 1;         ///< Index der Program Chain innerhalb des Titels
    int angleIndex = 1;         ///< Index des Kamera-Winkels (Angle)
    QString titleName;          ///< Name oder Beschreibung des Titels inklusive Größeninfo
    qint64 estimatedSize;       ///< Geschätzte Dateigröße in Bytes
    bool selectedForRip = true; ///< Gibt an, ob dieser Eintrag für den Kopiervorgang ausgewählt ist
    bool exportedToTs = false;  ///< Gibt an, ob der PGC als *.ts File exportiert wurde
    QVector<MediaStreamData*> streams; ///< Liste der zugeordneten Medien-Streams
};
Q_DECLARE_METATYPE(RipJobItem)

/**
 * @brief Verwaltet die Daten und den Zustand einer einzelnen physikalischen oder virtuellen Disc.
 * Hört auf das Pars-Signal des DriveManagers und bereitet die gefundenen Titel als RipJobItems auf.
 */
class MediaDisc : public QObject {
    Q_OBJECT
public:
    /**
     * @brief Konstruktor für eine Disc.
     * @param discIndex Fortlaufende Nummer der Disc im Multi-Disc-Verbund.
     * @param driveManager Zugeordneter Laufwerksmanager zum Auslesen der Medien.
     * @param parent QObject Elternobjekt.
     */
    explicit MediaDisc(int discIndex, DriveManager *driveManager, QObject *parent = nullptr);
    ~MediaDisc() override = default;

    /// Gibt den Disc-Index zurück.
    int discIndex() const { return m_discIndex; }

    /// Gibt den Titel der Disc zurück.
    QString discTitle() const { return m_discTitle; }

    /// Gibt den zugeordneten DriveManager zurück.
    DriveManager* driveManager() const { return m_driveManager; }

    /// Liefert die Liste aller auf der Disc gefundenen Rip-Jobs (Titel/Chain/Angle-Kombinationen).
    QVector<RipJobItem> jobs() const { return m_jobs; }

    /**
     * @brief Wendet externe Metadaten (z.B. von Film-/Serien-Aggregatoren) auf die Disc an.
     * @param metadata Metadaten-Struktur.
     */
    void applyMetadata(const MediaMetadata &metadata);

    void setDiscTitle(const QString &title) {
        m_discTitle = title;
    }

    void setJobs(const QVector<RipJobItem> &jobs) {
        m_jobs = jobs;
        emit discDataUpdated();
    }

public slots:
    /**
     * @brief Slot, der aufgerufen wird, sobald der DriveManager die DVD-IFO erfolgreich geparst hat.
     * Konvertiert die rohen Titel-Items in handhabbare RipJobItems.
     * @param title Name der DVD.
     * @param titles Vector der geparsten Titel-Elemente.
     */
    void onDvdParsed(const QString &title, const QVector<TitleItem> &titles);

signals:
    /// Signal, das ausgelöst wird, wenn sich Disc-Daten oder Jobs aktualisiert haben.
    void discDataUpdated();

private:
    int m_discIndex;                  ///< Eindeutige Nummer dieser Disc
    DriveManager *m_driveManager = nullptr; ///< Verknüpfter Laufwerksmanager
    QString m_discTitle;              ///< Ausgelesener Name/Titel der Disc
    MediaMetadata m_metadata;         ///< Metadaten der Disc (Titel, Jahr etc.)
    QVector<RipJobItem> m_jobs;       ///< Liste der verfügbaren Titel-/Job-Einträge
};
