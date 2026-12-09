#include <QDebug>
#include <QRegularExpression>

#include "DvdAnalyzer.h"
#include "SettingsManager.h"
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
 * \brief Prüft, ob ein langer Titel ein Single-TS mit gleichlangen, kapitelbasierten Episoden ist.
 */
bool DvdAnalyzer::isEpisodicChapterStream(const DvdTitleNode &title) {
    if (title.chains.isEmpty()) {
        qWarning() << "[DvdAnalyzer::isEpisodicChapterStream] Titel" << title.number << "hat keine Chains.";
        return false;
    }

    const auto &chain = title.chains[0];
    const auto &chapters = chain.chapters;

    if (chapters.size() < 2) {
        return false;
    }

    QVector<int> chapterDurations;
    for (int i = 0; i < chapters.size(); ++i) {
        int startSec = durationToSec(chapters[i].startTime);
        int endSec = (i + 1 < chapters.size()) ? durationToSec(chapters[i+1].startTime) : durationToSec(chain.duration);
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
DvdAnalyzer::OperationMode DvdAnalyzer::determineOperationMode(const DvdDiscNode &disc) {
    QList<MainFeature> episodes = findAllSeriesEpisodes(disc);

    if (episodes.size() >= 2) {
        return ModeSeries;
    }

    for (const auto &title : disc.titles) {
        int maxTitleSec = 0;
        for (const auto &chain : title.chains) {
            int sec = durationToSec(chain.duration);
            if (sec > maxTitleSec) maxTitleSec = sec;
        }

        if (maxTitleSec >= 3600) {
            if (isEpisodicChapterStream(title)) {
                return ModeSeries;
            }
        }
    }

    return ModeMovie;
}

int DvdAnalyzer::selectBestChainByLanguageChain(const DvdTitleNode &title, const QStringList &languageChain) {
    int bestChainIndex = 0;
    int maxDuration = -1;

    for (const QString &targetLang : languageChain) {
        if (targetLang.isEmpty()) continue;

        for (int c = 0; c < title.chains.size(); ++c) {
            const auto &chain = title.chains[c];
            int dur = durationToSec(chain.duration);

            bool languageMatch = false;
            for (const auto &audio : chain.audioStreams) {
                const QString lang = audio.language.trimmed();
                if (lang.compare(targetLang, Qt::CaseInsensitive) == 0) {
                    languageMatch = true;
                    break;
                }
            }

            if (languageMatch && dur > maxDuration) {
                maxDuration = dur;
                bestChainIndex = c;
            }
        }

        if (maxDuration != -1) {
            break;
        }
    }

    if (maxDuration == -1) {
        for (int c = 0; c < title.chains.size(); ++c) {
            int dur = durationToSec(title.chains[c].duration);
            if (dur > maxDuration) {
                maxDuration = dur;
                bestChainIndex = c;
            }
        }
    }

    return bestChainIndex;
}

DvdAnalyzer::MainFeature DvdAnalyzer::findBestMainFeature(const DvdDiscNode &disc) {
    MainFeature bestFeature;
    bestFeature.isHardcoreStructured = disc.isHardcore;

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
    int selectedVtsNum = 0;
    int selectedChainNum = 1;

    for (const auto &title : disc.titles) {
        if (bestFeature.isHardcoreStructured) {
            int bestChainIdx = selectBestChainByLanguageChain(title, languageChain);
            if (bestChainIdx >= 0 && bestChainIdx < title.chains.size()) {
                const auto &chain = title.chains[bestChainIdx];
                int totalSecs = durationToSec(chain.duration);
                if (totalSecs > maxDurationSec) {
                    maxDurationSec = totalSecs;
                    selectedTitleNum = title.number;
                    selectedVtsNum = title.vtsNumber;
                    selectedChainNum = chain.number;
                }
            }
        } else {
            for (const auto &chain : title.chains) {
                int totalSecs = durationToSec(chain.duration);
                if (totalSecs > maxDurationSec) {
                    maxDurationSec = totalSecs;
                    selectedTitleNum = title.number;
                    selectedVtsNum = title.vtsNumber;
                    selectedChainNum = chain.number;
                }
            }
        }
    }

    bestFeature.titleNumber = selectedTitleNum;
    bestFeature.vtsNumber = selectedVtsNum;
    bestFeature.pgcNumber = selectedChainNum;
    bestFeature.angleNumber = 1;

    return bestFeature;
}

DvdAnalyzer::MainFeature DvdAnalyzer::findFirstSeriesEpisode(const DvdDiscNode &disc) {
    auto allEps = findAllSeriesEpisodes(disc);
    if (!allEps.isEmpty()) {
        return allEps.first();
    }
    return MainFeature{};
}

QList<DvdAnalyzer::MainFeature> DvdAnalyzer::findAllSeriesEpisodes(const DvdDiscNode &disc) {
    QList<MainFeature> episodes;
    bool hardcore = disc.isHardcore;

    struct EpisodeCandidate {
        int titleNumber;
        int vtsNumber;
        int chainNumber;
        int durationSec;
    };
    QList<EpisodeCandidate> candidates;

    for (const auto &title : disc.titles) {
        for (const auto &chain : title.chains) {
            int totalSecs = durationToSec(chain.duration);
            int totalMinutes = totalSecs / 60;

            if (totalMinutes >= 15 && totalMinutes <= 59) {
                candidates.append({title.number, title.vtsNumber, chain.number, totalSecs});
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
        ep.vtsNumber = fc.vtsNumber;
        ep.pgcNumber = fc.chainNumber;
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

int DvdAnalyzer::findDominantDurationSec(const QVector<int> &durations, int toleranceSec) {
    if (durations.isEmpty()) return 0;

    int maxCount = 0;
    int dominantDuration = 0;

    for (int i = 0; i < durations.size(); ++i) {
        int ref = durations[i];
        if (ref < 300) continue; // Sehr kurze Trailer/Warning-Clips (< 5 Min) nicht als Episodenbasis werten

        int count = 0;
        for (int d : durations) {
            if (qAbs(d - ref) <= toleranceSec) {
                count++;
            }
        }

        if (count > maxCount) {
            maxCount = count;
            dominantDuration = ref;
        }
    }

    return dominantDuration;
}

/*!
 * \brief Autarke Kapitel- und Episodenanalyse für eine Chain unter Berücksichtigung von Clusterung und Menü-Zielen.
 */
QList<Episode> DvdAnalyzer::analyzeEpisodesForChain(int discNumber, int titleNumber, const DvdChainNode &chain) {
    QList<Episode> episodes;

    const auto &chapters = chain.chapters;
    QString chainDuration = chain.duration;
    int chainNumber = chain.number;

    if (chapters.isEmpty()) {
        Episode ep;
        ep.episodeNumber = 1;
        ep.discNumber = discNumber;
        ep.sourceTitleNumber = titleNumber;
        ep.sourcePgcNumber = chainNumber;
        ep.rawTitle = QString("Episode 1");
        ep.startzeit = "00:00:00";
        ep.endZeit = chainDuration;
        ep.startframe = 0;
        ep.endFrame = 0;
        ep.chapterIndex = -1;
        ep.selected = true;
        episodes.append(ep);
        return episodes;
    }

    // 1. Alle Kapitellaufzeiten in Sekunden erfassen
    QVector<int> chapterDurations;
    for (int i = 0; i < chapters.size(); ++i) {
        int startSec = durationToSec(chapters[i].startTime);
        int endSec = (i + 1 < chapters.size()) ? durationToSec(chapters[i + 1].startTime) : durationToSec(chainDuration);
        chapterDurations.append(qMax(0, endSec - startSec));
    }

    // 2. Dominierendes Laufzeit-Cluster ermitteln
    int dominantSec = findDominantDurationSec(chapterDurations, 180);
    const int toleranceSec = 180;

    int episodeCounter = 1;

    // 3. Kapitel bewerten
    for (int i = 0; i < chapters.size(); ++i) {
        QString startTime = chapters[i].startTime;
        int startFrame = chapters[i].startFrame;

        if (i == 0 && episodes.isEmpty()) {
            if (startTime != "00:00:00" || startFrame != 0) {
                startTime = "00:00:00";
                startFrame = 0;
            }
        }

        QString endTime = (i + 1 < chapters.size()) ? chapters[i + 1].startTime : chainDuration;
        int endFrame = (i + 1 < chapters.size()) ? chapters[i + 1].startFrame : 0;
        int durSec = chapterDurations[i];

        bool isClusterMatch = (dominantSec > 0) && (qAbs(durSec - dominantSec) <= toleranceSec);
        bool isPilotOrDouble = (dominantSec > 0) && (qAbs(durSec - (dominantSec * 2)) <= (toleranceSec * 2));
        bool hasMenuPoint = chapters[i].isMenuTarget;

        bool isRealEpisode = (isClusterMatch || isPilotOrDouble || hasMenuPoint);

        if (durSec < 300 && !hasMenuPoint) {
            isRealEpisode = false;
        }

        Episode ep;
        ep.discNumber = discNumber;
        ep.sourceTitleNumber = titleNumber;
        ep.sourcePgcNumber = chainNumber;
        ep.startzeit = startTime;
        ep.endZeit = endTime;
        ep.startframe = startFrame;
        ep.endFrame = endFrame;
        ep.chapterIndex = i;

        if (isRealEpisode) {
            ep.episodeNumber = episodeCounter++;
            ep.rawTitle = QString("Episode %1").arg(ep.episodeNumber);
            ep.selected = true;
        } else {
            ep.episodeNumber = -1;
            ep.rawTitle = QString("Extra / Bonus (%1)").arg(chapters[i].duration);
            ep.selected = false;
        }

        episodes.append(ep);
    }

    return episodes;
}