#include <QDebug>

#include "DvdAnalyzer.h"

DvdAnalyzer::MainFeature DvdAnalyzer::findFirstSeriesEpisode(const QList<TitleItem> &titles) {
    MainFeature firstEpisode;

    // Hilfsfunktion zum Umwandeln von "HH:MM:SS" in Sekunden
    auto durationToSec = [](const QString &durStr) {
        QStringList parts = durStr.split(':');
        if (parts.size() == 3) {
            return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
        }
        return 0;
    };

    // 1. Sammle alle validen Episoden im typischen Längenbereich (15 bis 59 Minuten) und deren Sekunden
    struct EpisodeCandidate {
        int titleNumber;
        int pgcNumber;
        int durationSec;
    };
    QList<EpisodeCandidate> candidates;

    for (const auto &title : titles) {
        if (!title.pgcs.isEmpty() && !title.pgcs[0].angles.isEmpty()) {
            QString durStr = title.pgcs[0].angles[0].duration;
            int totalSecs = durationToSec(durStr);
            int totalMinutes = totalSecs / 60;

            if (totalMinutes >= 15 && totalMinutes <= 59) {
                candidates.append({title.titleNumber, title.pgcs[0].pgcNumber, totalSecs});
            }
        }
    }

    if (candidates.isEmpty()) {
        return firstEpisode; // Fallback leer
    }

    // 2. Prüfen, ob der erste Kandidat eine Gesamtzusammenfassung ist
    int startIndex = 0;
    if (candidates.size() >= 3) {
        int firstDuration = candidates[0].durationSec;
        int sumRest = 0;
        for (int i = 1; i < candidates.size(); ++i) {
            sumRest += candidates[i].durationSec;
        }

        // Toleranz-Berechnung: Erlaubt z.B. bis zu 1 Minute (60 Sekunden) Abweichung
        // oder 2% der Gesamtlänge, je nachdem was großzügiger ist, um kleine Authoring-Unterschiede abzufangen.
        int allowedTolerance = qMax(60, static_cast<int>(firstDuration * 0.02));

        if (qAbs(firstDuration - sumRest) <= allowedTolerance) {
            qDebug() << "[DvdAnalyzer] Erster Chain als Gesamtzusammenfassung erkannt (Dauer:" << firstDuration
                     << "s, Summe der Rest-Episoden:" << sumRest << "s, Differenz innerhalb der Toleranz von" << allowedTolerance << "s). Überspringe auf erste echte Episode.";
            startIndex = 1; // Überspringe den ersten und nimm den zweiten
        }
    }

    // 3. Den finalen Startpunkt setzen
    firstEpisode.titleNumber = candidates[startIndex].titleNumber;
    firstEpisode.pgcNumber = candidates[startIndex].pgcNumber;
    firstEpisode.angleNumber = 1;

    qDebug() << "[DvdAnalyzer] Erste Serien-Episode ausgewählt -> Title:"
             << firstEpisode.titleNumber << "PGC:" << firstEpisode.pgcNumber;

    return firstEpisode;
}

// 1. Modus ermitteln (Beispielhafter Code, passe ihn an deine Kriterien an)
DvdAnalyzer::OperationMode DvdAnalyzer::determineOperationMode(const QList<TitleItem> &titles) {
    // Wenn z.B. viele gleichgroße Titel da sind -> Serie, ansonsten Movie
    if (titles.size() > 5) {
        return ModeSeries;
    }
    return ModeMovie;
}

// 2. Besten Hauptfilm ermitteln (Beispiel)
DvdAnalyzer::MainFeature DvdAnalyzer::findBestMainFeature(const QList<TitleItem> &titles) {
    MainFeature bestFeature;
    // Deine Logik zur Bestimmung des Hauptfilms...
    return bestFeature;
}
