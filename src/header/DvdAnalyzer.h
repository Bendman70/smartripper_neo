#pragma once

#include <QString>
#include <QList>
#include <QCoreApplication>
#include <dvdread/ifo_types.h>

struct TitleItem;
struct Episode;

/**
 * @class DvdAnalyzer
 * @brief Analysiert DVD-Strukturen, unterscheidet zwischen Simple- und Hardcore-Pfaden (Verschachtelungen)
 * und wendet intelligente Heuristiken zur Auswahl des Hauptfilms oder von Serien-Episoden an.
 */
class DvdAnalyzer {
    Q_DECLARE_TR_FUNCTIONS(DvdAnalyzer)

public:
    enum OperationMode {
        ModeMovie = 0,             ///< Spielfilm-Modus
        ModeSeries = 1,            ///< Serien-Modus (Typ 1: Separate PGCs/Titel pro Episode)
        ModeSeriesChapterBased = 2,///< Typ-2-Serie (Single-TS mit gleichmäßigen Kapitel-Episoden)
        ModeBackup = 3             ///< Vollständiger Backup-Modus
    };

    struct MainFeature {
        int titleNumber = 1;
        int pgcNumber = 1;
        int angleNumber = 1;
        bool isHardcoreStructured = false;
        QString startTime = "00:00:00";
        QString endTime = "00:00:00";
    };

    static bool isHardcoreStructure(const QList<TitleItem> &titles);
    static OperationMode determineOperationMode(const QList<TitleItem> &titles);
    static MainFeature findBestMainFeature(const QList<TitleItem> &titles);
    static MainFeature findFirstSeriesEpisode(const QList<TitleItem> &titles);
    static QList<MainFeature> findAllSeriesEpisodes(const QList<TitleItem> &titles);
    static bool isEpisodicChapterStream(const TitleItem &title);
    static QString cleanMediaTitle(const QString &rawTitle);

    /**
     * @brief Autarke Kapitel- und Episodenanalyse für einen PGC über das TitleItem (vollständig typenentkoppelt).
     */
    static QList<Episode> analyzeEpisodesForPgc(int discNumber, const TitleItem &titleItem, int pgcNumber);

private:
    static int selectBestPgcByLanguageChain(const TitleItem &title, const QStringList &languageChain);
};