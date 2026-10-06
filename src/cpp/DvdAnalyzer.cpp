#include <QDebug>
#include "DvdAnalyzer.h"

// Hilfsfunktion zum Umwandeln von "HH:MM:SS" in Sekunden
static int durationToSec(const QString &durStr) {
    QStringList parts = durStr.split(':');
    if (parts.size() == 3) {
        return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
    }
    return 0;
}

// 1. Modus ermitteln
DvdAnalyzer::OperationMode DvdAnalyzer::determineOperationMode(const QList<TitleItem> &titles) {
    // Nutzen Sie die bereits vorhandene Logik, die alle PGCs durchsucht
    // und Play-All-Container korrekt herausfiltriert.
    QList<MainFeature> episodes = findAllSeriesEpisodes(titles);

    // Wenn wir gültige Serien-Episoden gefunden haben (ab 2 oder 3 Episoden), ist es eine Serie
    if (episodes.size() >= 2) {
        qDebug() << "[DvdAnalyzer] Modus-Erkennung: Serie (Episoden-Anzahl:" << episodes.size() << ")";
        return ModeSeries;
    }

    qDebug() << "[DvdAnalyzer] Modus-Erkennung: Spielfilm";
    return ModeMovie;
}

// 2. Besten Hauptfilm ermitteln (Sucht nach der längsten Laufzeit)
DvdAnalyzer::MainFeature DvdAnalyzer::findBestMainFeature(const QList<TitleItem> &titles) {
    MainFeature bestFeature;
    int maxDurationSec = -1;

    for (const auto &title : titles) {
        for (int p = 0; p < title.pgcs.size(); ++p) {
            const auto &pgc = title.pgcs[p];
            if (!pgc.angles.isEmpty()) {
                int totalSecs = durationToSec(pgc.angles[0].duration);
                if (totalSecs > maxDurationSec) {
                    maxDurationSec = totalSecs;
                    bestFeature.titleNumber = title.titleNumber;
                    bestFeature.pgcNumber = pgc.pgcNumber;
                    bestFeature.angleNumber = 1;
                }
            }
        }
    }

    qDebug() << "[DvdAnalyzer] Bestes Hauptfeature ermittelt -> Title:"
             << bestFeature.titleNumber << "PGC:" << bestFeature.pgcNumber << "(Dauer:" << maxDurationSec << "s)";

    return bestFeature;
}

// 3. Erste Serien-Episode ermitteln (Rückwärtskompatibilität)
DvdAnalyzer::MainFeature DvdAnalyzer::findFirstSeriesEpisode(const QList<TitleItem> &titles) {
    auto allEps = findAllSeriesEpisodes(titles);
    if (!allEps.isEmpty()) {
        return allEps.first();
    }
    return MainFeature{};
}

// 4. NEU: Alle Serien-Episoden ermitteln
QList<DvdAnalyzer::MainFeature> DvdAnalyzer::findAllSeriesEpisodes(const QList<TitleItem> &titles) {
    QList<MainFeature> episodes;

    struct EpisodeCandidate {
        int titleNumber;
        int pgcNumber;
        int durationSec;
    };
    QList<EpisodeCandidate> candidates;

    for (const auto &title : titles) {
        for (int p = 0; p < title.pgcs.size(); ++p) {
            const auto &pgc = title.pgcs[p];
            if (!pgc.angles.isEmpty()) {
                int totalSecs = durationToSec(pgc.angles[0].duration);
                int totalMinutes = totalSecs / 60;

                if (totalMinutes >= 15 && totalMinutes <= 59) {
                    candidates.append({title.titleNumber, pgc.pgcNumber, totalSecs});
                }
            }
        }
    }

    if (candidates.isEmpty()) {
        return episodes;
    }

    // Prüfen, ob der erste Kandidat eine Gesamtzusammenfassung (Play-All) ist
    int startIndex = 0;
    if (candidates.size() >= 3) {
        int firstDuration = candidates[0].durationSec;
        int sumRest = 0;
        for (int i = 1; i < candidates.size(); ++i) {
            sumRest += candidates[i].durationSec;
        }

        int allowedTolerance = qMax(60, static_cast<int>(firstDuration * 0.02));
        if (qAbs(firstDuration - sumRest) <= allowedTolerance) {
            qDebug() << "[DvdAnalyzer] Gesamtzusammenfassung erkannt, überspringe ersten Index.";
            startIndex = 1;
        }
    }

    // Alle gültigen Episoden ab startIndex übernehmen
    for (int i = startIndex; i < candidates.size(); ++i) {
        MainFeature ep;
        ep.titleNumber = candidates[i].titleNumber;
        ep.pgcNumber = candidates[i].pgcNumber;
        ep.angleNumber = 1;
        episodes.append(ep);
    }

    qDebug() << "[DvdAnalyzer] Gefundene Serien-Episoden Anzahl:" << episodes.size();
    return episodes;
}