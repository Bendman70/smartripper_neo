#include "DvdAnalyzer.h"
#include <QStringList>
#include <QDebug>

DvdAnalyzer::OperationMode DvdAnalyzer::determineOperationMode(const QList<TitleItem> &titles) {
    int significantTitlesCount = 0;
    int longestDurationMinutes = 0;
    int mediumLengthCount = 0;

    for (const auto &title : titles) {
        if (!title.pgcs.isEmpty() && !title.pgcs[0].angles.isEmpty()) {
            QString durStr = title.pgcs[0].angles[0].duration; // Format "HH:MM:SS"
            QStringList parts = durStr.split(':');
            if (parts.size() == 3) {
                int totalMinutes = parts[0].toInt() * 60 + parts[1].toInt();

                if (totalMinutes > longestDurationMinutes) {
                    longestDurationMinutes = totalMinutes;
                }

                // Typische Serien-Episode: zwischen 20 und 60 Minuten
                if (totalMinutes >= 20 && totalMinutes <= 60) {
                    mediumLengthCount++;
                }
                // Signifikanter Inhalt (> 15 Minuten)
                if (totalMinutes > 15) {
                    significantTitlesCount++;
                }
            }
        }
    }

    // Heuristik-Entscheidung
    if (mediumLengthCount >= 2 || significantTitlesCount >= 3) {
        qDebug() << "[DvdAnalyzer] Als SERIE erkannt (Episoden-Anzahl:" << mediumLengthCount << ")";
        return ModeSeries;
    } else {
        qDebug() << "[DvdAnalyzer] Als MOVIE erkannt (Längster Titel:" << longestDurationMinutes << "Min)";
        return ModeMovie;
    }
}

DvdAnalyzer::MainFeature DvdAnalyzer::findBestMainFeature(const QList<TitleItem> &titles) {
    MainFeature bestFeature;
    int maxDurationSec = -1;

    for (const auto &title : titles) {
        for (const auto &pgc : title.pgcs) {
            if (!pgc.angles.isEmpty()) {
                QStringList parts = pgc.angles[0].duration.split(':');
                if (parts.size() == 3) {
                    int secs = parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
                    if (secs > maxDurationSec) {
                        maxDurationSec = secs;
                        bestFeature.titleNumber = title.titleNumber;
                        bestFeature.pgcNumber = pgc.pgcNumber;
                        bestFeature.angleNumber = 1; // Standardmäßig erster Angle
                    }
                }
            }
        }
    }

    qDebug() << "[DvdAnalyzer] Bester Hauptfilm gefunden -> Title:" << bestFeature.titleNumber
             << "PGC:" << bestFeature.pgcNumber << "Dauer (Sek):" << maxDurationSec;

    return bestFeature;
}

DvdAnalyzer::MainFeature DvdAnalyzer::findFirstSeriesEpisode(const QList<TitleItem> &titles) {
    MainFeature firstEpisode;

    for (const auto &title : titles) {
        if (!title.pgcs.isEmpty() && !title.pgcs[0].angles.isEmpty()) {
            QString durStr = title.pgcs[0].angles[0].duration;
            QStringList parts = durStr.split(':');
            if (parts.size() == 3) {
                int totalMinutes = parts[0].toInt() * 60 + parts[1].toInt();

                // Typischer Längenbereich für eine Serien-Episode (z.B. 15 bis 59 Minuten)
                if (totalMinutes >= 15 && totalMinutes <= 59) {
                    firstEpisode.titleNumber = title.titleNumber;
                    firstEpisode.pgcNumber = title.pgcs[0].pgcNumber;
                    firstEpisode.angleNumber = 1;

                    qDebug() << "[DvdAnalyzer] Erste Serien-Episode gefunden -> Title:"
                             << firstEpisode.titleNumber << "PGC:" << firstEpisode.pgcNumber;
                    return firstEpisode; // Wir nehmen direkt die erste passende
                }
            }
        }
    }

    // Fallback auf Titel 1, PGC 1, falls keine passende Länge gefunden wurde
    return firstEpisode;
}