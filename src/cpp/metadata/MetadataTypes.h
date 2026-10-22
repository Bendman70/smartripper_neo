#pragma once

#include <QString>
#include <QList>
#include <QByteArray>
#include <QObject>

// Informationen zu einzelnen Audio- oder Untertitelspuren
struct TrackMetadata {
    int streamIndex = 0;
    QString streamType;       // "Audio" oder "Untertitel"
    QString language;         // ISO 639-2 Code (z.B. "ger", "eng")
    QString trackName;        // z.B. "German AC3 5.1", "Director's Commentary"
    bool isDefault = false;   // MKV Flag: Default-Spur
    bool isForced = false;    // MKV Flag: Erzwungene Untertitel
};

// Kapitel-Informationen (können von DVD oder Online-DB kommen)
struct ChapterMetadata {
    int chapterIndex = 1;
    QString startTime;        // Format "HH:MM:SS.mmm"
    QString name;             // Kapitelname (z.B. "Kapitel 1" oder Szenenname)
};

// Einzelne Episode (für Serien-Modus)
struct EpisodeMetadata {
    int seasonNumber = 1;
    int episodeNumber = 1;
    QString title;            // Episodentitel
    QString overview;         // Inhaltsangabe der Episode
    QList<ChapterMetadata> chapters;
    QList<TrackMetadata> tracks;
};

// Das absolute Maximum, das ein MKV-Container aufnehmen kann
struct MediaMetadata {
    Q_GADGET
    Q_PROPERTY(QString providerName MEMBER providerName)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString subTitle MEMBER subTitle)
    Q_PROPERTY(QString originalTitle MEMBER originalTitle)
    Q_PROPERTY(QString synopsis MEMBER synopsis)
    Q_PROPERTY(QString releaseDate MEMBER releaseDate)
    Q_PROPERTY(QString studio MEMBER studio)
    Q_PROPERTY(QString genre MEMBER genre)
    Q_PROPERTY(QString country MEMBER country)
    Q_PROPERTY(QString coverArtUrl MEMBER coverArtUrl)
    Q_PROPERTY(bool isSeries MEMBER isSeries)

public:
    QString providerName;     // z.B. "TMDb"

    // 1. Globale MKV Segment-Tags
    QString title;            // Haupttitel (Film- oder Serienglobaltitel)
    QString subTitle;         // Untertitel / Edition (z.B. "Director's Cut")
    QString originalTitle;    // Originaltitel
    QString synopsis;         // Beschreibung / Plot
    QString releaseDate;      // Veröffentlichungsdatum / Jahr (z.B. "2026")
    QString studio;           // Produktionsstudio / Publisher
    QString genre;            // Genres (kommagetrennt)
    QString country;          // Herstellungsland
    QByteArray coverData;     // Binärdaten des Filmcovers

    // 2. Attachments (Anhänge im MKV, z.B. Cover-Art / Poster)
    QString coverArtUrl;      // URL zum Download des Posters
    QByteArray coverArtData;  // Binärdaten des Covers (w direkt ins MKV gebettet)

    // 3. Modus-spezifische Daten
    bool isSeries = false;
    QList<EpisodeMetadata> episodes; // Für Serien: Alle Episoden mit ihren Tracks/Kapiteln

    // Für Spielfilme (Einzelner Stream)
    QList<ChapterMetadata> movieChapters;
    QList<TrackMetadata> movieTracks;
};
Q_DECLARE_METATYPE(MediaMetadata)