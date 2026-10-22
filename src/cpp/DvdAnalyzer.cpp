#include <QDebug>
#include <QRegularExpression>

#include "DvdAnalyzer.h"
#include "DvdReader.h"
#include "SettingsManager.h"
#include "WorkspaceManager.h"
#include "MediaEpisodes.h"

// Hilfsfunktion zum Umwandeln von "HH:MM:SS" in Sekunden
static int durationToSec(const QString &durStr) {
    QStringList parts = durStr.split(':');
    if (parts.size() == 3) {
        return parts[0].toInt() * 3600 + parts[1].toInt() * 60 + parts[2].toInt();
    }
    return 0;
}

/*!
 * \brief Prüft, ob eine DVD komplexe, verschachtelte Strukturen (Multi-PGCs, Playlists) aufweist.
 */
bool DvdAnalyzer::isHardcoreStructure(const QList<TitleItem> &titles) {
    QTextStream *stream = WorkspaceManager::instance().logStream();
    int logLevel = WorkspaceManager::instance().getSettingsLogLevel();

    for (const auto &title : titles) {
        if (title.pgcs.size() > 1) {
            int firstDuration = -1;
            int matchingDurationCount = 0;

            for (const auto &pgc : title.pgcs) {
                if (!pgc.angles.isEmpty()) {
                    int dur = durationToSec(pgc.angles[0].duration);
                    if (firstDuration == -1) {
                        firstDuration = dur;
                    } else if (qAbs(dur - firstDuration) < 5) {
                        matchingDurationCount++;
                    }
                }
            }

            if (matchingDurationCount >= 2) {
                QString msg = tr("[DvdAnalyzer] Hardcore-Struktur erkannt! Mehrere PGCs mit identischer Laufzeit in Titel/VTS %1.").arg(title.titleNumber);
                qDebug() << qPrintable(msg);
                if (stream && logLevel >= 1) {
                    *stream << "[INFO] " << msg << "\n";
                    stream->flush();
                }
                return true;
            }
        }
    }
    return false;
}

/*!
 * \brief Prüft, ob ein langer Titel ein Single-TS mit gleichlangen, kapitelbasierten Episoden ist.
 */
bool DvdAnalyzer::isEpisodicChapterStream(const TitleItem &title) {
    if (title.pgcs.isEmpty()) {
        qWarning() << "[DvdAnalyzer::isEpisodicChapterStream] Titel" << title.titleNumber << "hat keine PGCs.";
        return false;
    }

    const auto &pgc = title.pgcs[0];
    if (pgc.angles.isEmpty()) {
        qWarning() << "[DvdAnalyzer::isEpisodicChapterStream] PGC" << pgc.pgcNumber << "in Titel" << title.titleNumber << "hat keine Angles.";
        return false;
    }

    const auto &angle = pgc.angles[0];
    const auto &chapters = angle.chapters;

    if (chapters.size() < 2) {
        return false;
    }

    QVector<int> chapterDurations;
    for (int i = 0; i < chapters.size(); ++i) {
        int startSec = durationToSec(chapters[i]->startTime());
        int endSec = (i + 1 < chapters.size()) ? durationToSec(chapters[i+1]->startTime()) : durationToSec(angle.duration);
        int durationSec = endSec - startSec;

        if (durationSec > 600) {
            chapterDurations.append(durationSec);
        }
    }

    if (chapterDurations.size() < 2) {
        return false;
    }

    int totalSum = 0;
    for (int dur : chapterDurations) {
        totalSum += dur;
    }
    int averageDuration = totalSum / chapterDurations.size();

    const int toleranceSec = 180;
    int matchingCount = 0;

    for (int dur : chapterDurations) {
        if (qAbs(dur - averageDuration) <= toleranceSec) {
            matchingCount++;
        }
    }

    double consistencyRatio = static_cast<double>(matchingCount) / chapterDurations.size();
    return consistencyRatio >= 0.75;
}

/*!
 * \brief Ermittelt den Betriebsmodus (Spielfilm oder Serie) der DVD.
 */
DvdAnalyzer::OperationMode DvdAnalyzer::determineOperationMode(const QList<TitleItem> &titles) {
    QList<MainFeature> episodes = findAllSeriesEpisodes(titles);

    if (episodes.size() >= 2) {
        return ModeSeries;
    }

    for (const auto &title : titles) {
        int maxTitleSec = 0;
        for (const auto &pgc : title.pgcs) {
            if (!pgc.angles.isEmpty()) {
                int sec = durationToSec(pgc.angles[0].duration);
                if (sec > maxTitleSec) maxTitleSec = sec;
            }
        }

        if (maxTitleSec >= 3600) {
            if (isEpisodicChapterStream(title)) {
                return ModeSeries;
            }
        }
    }

    return ModeMovie;
}

int DvdAnalyzer::selectBestPgcByLanguageChain(const TitleItem &title, const QStringList &languageChain) {
    int bestPgcIndex = 0;
    int maxDuration = -1;

    for (const QString &targetLang : languageChain) {
        if (targetLang.isEmpty()) continue;

        for (int p = 0; p < title.pgcs.size(); ++p) {
            const auto &pgc = title.pgcs[p];
            if (pgc.angles.isEmpty()) continue;

            const auto &angle = pgc.angles[0];
            int dur = durationToSec(angle.duration);

            bool languageMatch = false;
            for (const auto &audio : angle.audioStreams) {
                QString lang(audio.languageCode);
                if (lang.trimmed().compare(targetLang, Qt::CaseInsensitive) == 0) {
                    languageMatch = true;
                    break;
                }
            }

            if (languageMatch && dur > maxDuration) {
                maxDuration = dur;
                bestPgcIndex = p;
            }
        }

        if (maxDuration != -1) {
            break;
        }
    }

    if (maxDuration == -1) {
        for (int p = 0; p < title.pgcs.size(); ++p) {
            if (!title.pgcs[p].angles.isEmpty()) {
                int dur = durationToSec(title.pgcs[p].angles[0].duration);
                if (dur > maxDuration) {
                    maxDuration = dur;
                    bestPgcIndex = p;
                }
            }
        }
    }

    return bestPgcIndex;
}

DvdAnalyzer::MainFeature DvdAnalyzer::findBestMainFeature(const QList<TitleItem> &titles) {
    MainFeature bestFeature;
    bestFeature.isHardcoreStructured = isHardcoreStructure(titles);

    QVariant mainLangVar = SettingsManager::instance()->getSetting("gen", "main_lang");
    QVariant sec1LangVar = SettingsManager::instance()->getSetting("gen", "1_sec_lang");
    QVariant sec2LangVar = SettingsManager::instance()->getSetting("gen", "2_sec_lang");

    QString mainLang = mainLangVar.isValid() ? mainLangVar.toString().trimmed() : "de";
    QString sec1Lang = sec1LangVar.isValid() ? sec1LangVar.toString().trimmed() : QString();
    QString sec2Lang = sec2LangVar.isValid() ? sec2LangVar.toString().trimmed() : QString();

    if (mainLang.isEmpty()) mainLang = "de";

    QStringList languageChain;
    languageChain.append(mainLang);
    if (!sec1Lang.isEmpty()) languageChain.append(sec1Lang);
    if (!sec2Lang.isEmpty()) languageChain.append(sec2Lang);

    int maxDurationSec = -1;
    int selectedTitleNum = 1;
    int selectedPgcNum = 1;

    for (const auto &title : titles) {
        if (bestFeature.isHardcoreStructured) {
            int bestPgcIdx = selectBestPgcByLanguageChain(title, languageChain);
            if (bestPgcIdx >= 0 && bestPgcIdx < title.pgcs.size()) {
                const auto &pgc = title.pgcs[bestPgcIdx];
                int totalSecs = durationToSec(pgc.angles[0].duration);
                if (totalSecs > maxDurationSec) {
                    maxDurationSec = totalSecs;
                    selectedTitleNum = title.titleNumber;
                    selectedPgcNum = pgc.pgcNumber;
                }
            }
        } else {
            for (int p = 0; p < title.pgcs.size(); ++p) {
                const auto &pgc = title.pgcs[p];
                if (!pgc.angles.isEmpty()) {
                    int totalSecs = durationToSec(pgc.angles[0].duration);
                    if (totalSecs > maxDurationSec) {
                        maxDurationSec = totalSecs;
                        selectedTitleNum = title.titleNumber;
                        selectedPgcNum = pgc.pgcNumber;
                    }
                }
            }
        }
    }

    bestFeature.titleNumber = selectedTitleNum;
    bestFeature.pgcNumber = selectedPgcNum;
    bestFeature.angleNumber = 1;

    return bestFeature;
}

DvdAnalyzer::MainFeature DvdAnalyzer::findFirstSeriesEpisode(const QList<TitleItem> &titles) {
    auto allEps = findAllSeriesEpisodes(titles);
    if (!allEps.isEmpty()) {
        return allEps.first();
    }
    return MainFeature{};
}

QList<DvdAnalyzer::MainFeature> DvdAnalyzer::findAllSeriesEpisodes(const QList<TitleItem> &titles) {
    QList<MainFeature> episodes;
    bool hardcore = isHardcoreStructure(titles);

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

    QList<EpisodeCandidate> filteredCandidates;
    for (const auto &cand : candidates) {
        bool isDuplicate = false;
        if (hardcore) {
            for (const auto &fc : filteredCandidates) {
                if (qAbs(cand.durationSec - fc.durationSec) < 3) {
                    isDuplicate = true;
                    break;
                }
            }
        }
        if (!isDuplicate) {
            filteredCandidates.append(cand);
        }
    }

    for (const auto &fc : filteredCandidates) {
        MainFeature ep;
        ep.titleNumber = fc.titleNumber;
        ep.pgcNumber = fc.pgcNumber;
        ep.angleNumber = 1;
        ep.isHardcoreStructured = hardcore;
        episodes.append(ep);
    }

    return episodes;
}

QString DvdAnalyzer::cleanMediaTitle(const QString &rawTitle) {
    QString cleanedTitle = rawTitle;
    cleanedTitle.replace('.', ' ');
    cleanedTitle.replace('_', ' ');

    QRegularExpression junkRegex(R"(\b(DVD|DISC|DISK|VOL|PART|CD|TEIL)[\\s_.-]*\d*\b)", QRegularExpression::CaseInsensitiveOption);
    cleanedTitle.remove(junkRegex);

    QRegularExpression yearRegex(R"(\b(19\d{2}|20\d{2})\b)");
    cleanedTitle.remove(yearRegex);

    cleanedTitle.replace(QRegularExpression(R"(\s+)"), " ");
    return cleanedTitle.trimmed();
}

/*!
 * \brief Autarke Kapitel- und Episodenanalyse für einen PGC (direkt ohne Zeiger-Umwege).
 */
QList<Episode> DvdAnalyzer::analyzeEpisodesForPgc(int discNumber, const TitleItem &titleItem, int pgcNumber) {
    QList<Episode> episodes;

    for (const auto &pgc : titleItem.pgcs) {
        if (pgc.pgcNumber == pgcNumber) {
            if (pgc.angles.isEmpty()) return episodes;

            const auto &angle = pgc.angles[0];
            const auto &chapters = angle.chapters;
            QString pgcDuration = angle.duration;

            int titleNumber = titleItem.titleNumber;
            int episodeCounter = 1; // PGC-interne Durchnummerierung beginnt strikt bei 1

            if (chapters.isEmpty()) {
                Episode ep;
                ep.episodeNumber = episodeCounter++;
                ep.discNumber = discNumber;
                ep.sourceTitleNumber = titleNumber;
                ep.sourcePgcNumber = pgcNumber;
                ep.rawTitle = QString("Episode %1").arg(ep.episodeNumber);
                ep.startzeit = "00:00:00";
                ep.endZeit = pgcDuration;
                ep.startframe = 0;
                ep.endFrame = 0;
                ep.chapterIndex = -1;
                episodes.append(ep);
                return episodes;
            }

            // Szenario 3: Prüfen auf Vorspann / Intro / Recap vor der ersten offiziellen Kapitelmarke (> 60s)
            int firstChapStartSec = durationToSec(chapters[0]->startTime());
            if (firstChapStartSec > 60) {
                Episode introEp;
                introEp.episodeNumber = episodeCounter++;
                introEp.discNumber = discNumber;
                introEp.sourceTitleNumber = titleNumber;
                introEp.sourcePgcNumber = pgcNumber;
                introEp.rawTitle = QObject::tr("Vorspann / Prolog");
                introEp.startzeit = "00:00:00";
                introEp.endZeit = chapters[0]->startTime();
                introEp.startframe = 0;
                introEp.endFrame = chapters[0]->startFrame();
                introEp.chapterIndex = -1;
                episodes.append(introEp);
            }

            // Szenario 1 & 2: Reguläre Kapitel verarbeiten
            for (int i = 0; i < chapters.size(); ++i) {
                QString startTime = chapters[i]->startTime();
                int startFrame = chapters[i]->startFrame();

                if (i == 0 && episodes.isEmpty()) {
                    if (startTime != "00:00:00" || startFrame != 0) {
                        startTime = "00:00:00";
                        startFrame = 0;
                    }
                }

                QString endTime = (i + 1 < chapters.size()) ? chapters[i + 1]->startTime() : pgcDuration;
                int endFrame = (i + 1 < chapters.size()) ? chapters[i + 1]->startFrame() : 0;

                Episode ep;
                ep.episodeNumber = episodeCounter++;
                ep.discNumber = discNumber;
                ep.sourceTitleNumber = titleNumber;
                ep.sourcePgcNumber = pgcNumber;
                ep.rawTitle = QString("Episode %1").arg(ep.episodeNumber - (episodes.size() > 1 && episodes.first().chapterIndex == -1 ? 1 : 0));
                ep.startzeit = startTime;
                ep.endZeit = endTime;
                ep.startframe = startFrame;
                ep.endFrame = endFrame;
                ep.chapterIndex = i;

                episodes.append(ep);
            }

            return episodes;
        }
    }

    return episodes;
}