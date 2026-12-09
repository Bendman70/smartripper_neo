#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include <QRegularExpression>

/**
 * @struct Episode
 * @brief Repräsentiert die konkreten Zeit- und Schnittmarken sowie Metadaten einer einzelnen Episode.
 */
struct Episode {
    Q_GADGET
    Q_PROPERTY(int episodeNumber MEMBER episodeNumber)
    Q_PROPERTY(int discNumber MEMBER discNumber)
    Q_PROPERTY(int sourceTitleNumber MEMBER sourceTitleNumber) // <-- Harter Link zum Quell-Titel
    Q_PROPERTY(int sourcePgcNumber MEMBER sourcePgcNumber)     // <-- Harter Link zum Quell-PGC
    Q_PROPERTY(QString rawTitle MEMBER rawTitle)
    Q_PROPERTY(QString finalFileName MEMBER finalFileName)
    Q_PROPERTY(bool selected MEMBER selected)
    Q_PROPERTY(QString startzeit MEMBER startzeit)
    Q_PROPERTY(QString endZeit MEMBER endZeit)
    Q_PROPERTY(int startframe MEMBER startframe)
    Q_PROPERTY(int endFrame MEMBER endFrame)
    Q_PROPERTY(int chapterIndex MEMBER chapterIndex)

public:
    int episodeNumber = 1;          ///< Fortlaufende Episodennummer innerhalb des PGCs (beginnend bei 1)
    int discNumber = 1;             ///< Die Disc-Nummer
    int sourceTitleNumber = 1;      ///< Quell-Titelnummer (VTS)
    int sourcePgcNumber = 1;        ///< Quell-PGC-Nummer
    QString rawTitle;               ///< Name der Episode / des Kapitels
    QString finalFileName;          ///< Formatierter Dateiname
    bool selected = true;           ///< Selektions-Flag

    QString startzeit;              ///< Startzeit "HH:MM:SS"
    QString endZeit;                ///< Endzeit "HH:MM:SS"
    int startframe = 0;             ///< Startframe
    int endFrame = 0;               ///< Endframe
    int chapterIndex = -1;          ///< Zugehöriger Kapitel-Index
};
Q_DECLARE_METATYPE(Episode)

/**
 * @class MediaEpisodes
 * @brief Container-Klasse zur Verwaltung einer logischen Mediengruppe (z. B. einer DVD-Staffel).
 */
class MediaEpisodes : public QObject {
    Q_OBJECT
    Q_PROPERTY(int seasonNumber READ seasonNumber WRITE setSeasonNumber NOTIFY seasonNumberChanged)
    Q_PROPERTY(QString seasonName READ seasonName WRITE setSeasonName NOTIFY seasonNameChanged)
    Q_PROPERTY(QString seriesName READ seriesName WRITE setSeriesName NOTIFY seriesNameChanged)
    Q_PROPERTY(int discNumber READ discNumber CONSTANT)
    Q_PROPERTY(QString sourceDiscId MEMBER sourceDiscId)
    Q_PROPERTY(QString sourceFileName MEMBER sourceFileName)
    Q_PROPERTY(int sourceTitleNumber MEMBER sourceTitleNumber)
    Q_PROPERTY(int sourcePgcNumber MEMBER sourcePgcNumber)

public:
    explicit MediaEpisodes(int discIndex, QObject *parent = nullptr);
    ~MediaEpisodes() override = default;

    int seasonNumber() const;
    void setSeasonNumber(int num);

    QString seasonName() const;
    void setSeasonName(const QString &name);

    QString seriesName() const;
    void setSeriesName(const QString &name);

    int discNumber() const;

    // --- Quell-Bezug (DVD-Struktur) ---
    QString sourceDiscId;
    QString sourceFileName;
    int sourceTitleNumber = 1;
    int sourcePgcNumber = 1;

    QList<Episode> episodes() const;
    void setEpisodes(const QList<Episode> &episodes);

    /**
     * @brief Setzt den Titel (rawTitle) einer bestimmten Episode (für Inline-Editing / Umbenennen).
     */
    Q_INVOKABLE void setEpisodeRawTitle(int episodeNumber, const QString &newTitle);

    /**
     * @brief Setzt den Selektionsstatus einer bestimmten Episode.
     */
    Q_INVOKABLE void setEpisodeSelected(int episodeNumber, bool selected);

    /**
     * @brief Fügt eine Episode mit exakter PGC-Verlinkung hinzu.
     */
    void addEpisode(int epNum, int titleNum, int pgcNum, const QString &rawTitle, const QString &startTime, const QString &endTime, int startFrame, int endFrame, int chapterIdx = -1);

    // Abwärtskompatible Signatur für bestehende Aufrufe ohne direkte PGC-Parameter
    void addEpisode(int epNum, const QString &rawTitle, const QString &startTime, const QString &endTime, int startFrame, int endFrame, int chapterIdx = -1);

    void clear();

signals:
    void seasonNumberChanged();
    void seasonNameChanged();
    void seriesNameChanged();
    void episodesUpdated();

private:
    void updateFinalFileName(Episode &ep);

    int m_seasonNumber = 1;
    QString m_seasonName;
    QString m_seriesName = "Series";
    int m_discNumber = 1;
    QList<Episode> m_episodes;
};