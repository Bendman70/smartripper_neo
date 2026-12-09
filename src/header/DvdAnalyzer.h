#pragma once

#include <QString>
#include <QList>
#include <QVector>
#include <QCoreApplication>
#include "DvdReader.h"

struct Episode;

/**
 * @class DvdAnalyzer
 * @brief Analysiert DVD-Strukturen anhand des Disc-Baums (DvdDiscNode)
 * und wendet Heuristiken für Spielfilme oder Serien an.
 */
class DvdAnalyzer {
    Q_DECLARE_TR_FUNCTIONS(DvdAnalyzer)

public:
    enum OperationMode {
        ModeMovie = 0,             ///< Spielfilm-Modus
        ModeSeries = 1,            ///< Serien-Modus (Typ 1: Separate Chains/Titel pro Episode)
        ModeSeriesChapterBased = 2,///< Typ-2-Serie (Single-TS mit gleichmäßigen Kapitel-Episoden)
        ModeBackup = 3             ///< Vollständiger Backup-Modus
    };

    struct MainFeature {
        int titleNumber = 1;
        int pgcNumber = 1;
        int angleNumber = 1;
        int vtsNumber = 0;
        bool isHardcoreStructured = false;
        QString startTime = "00:00:00";
        QString endTime = "00:00:00";
    };

    static OperationMode determineOperationMode(const DvdDiscNode &disc);
    static MainFeature findBestMainFeature(const DvdDiscNode &disc);
    static MainFeature findFirstSeriesEpisode(const DvdDiscNode &disc);
    static QList<MainFeature> findAllSeriesEpisodes(const DvdDiscNode &disc);
    static bool isEpisodicChapterStream(const DvdTitleNode &title);
    static QString cleanMediaTitle(const QString &rawTitle);

    /**
     * @brief Analysiert Kapitel und Episoden für eine spezifische Chain.
     */
    static QList<Episode> analyzeEpisodesForChain(int discNumber, int titleNumber, const DvdChainNode &chain);
    /**
     * @brief Findet das dominierende Laufzeit-Cluster (Standard-Episodendauer) ohne starre Min/Max-Grenzen.
     */
    static int findDominantDurationSec(const QVector<int> &durations, int toleranceSec = 180);

private:
    static int selectBestChainByLanguageChain(const DvdTitleNode &title, const QStringList &languageChain);
};