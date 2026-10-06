#pragma once

#include <QString>
#include <QList>
#include "Backend.h" // Für TitleItem
#include <dvdread/ifo_types.h>

struct TitleItem;

class DvdAnalyzer {
public:
    enum OperationMode {
        ModeMovie = 0,
        ModeSeries = 1,
        ModeBackup = 2
    };

    // Struktur für den empfohlenen Hauptfilm
    struct MainFeature {
        int titleNumber = 1;
        int pgcNumber = 1;
        int angleNumber = 1;
    };

    // Erkennt den Modus
    static OperationMode determineOperationMode(const QList<TitleItem> &titles);

    // Ermittelt den Hauptfilm (für den Movie-Modus)
    static MainFeature findBestMainFeature(const QList<TitleItem> &titles);

    // Ermittelt die erst Episode (für den Serien-Modus)
    static MainFeature findFirstSeriesEpisode(const QList<TitleItem> &titles);

    // Liefert alle gefundene Episoden-PGCs einer Serie zurück
    static QList<MainFeature> findAllSeriesEpisodes(const QList<TitleItem> &titles);
};