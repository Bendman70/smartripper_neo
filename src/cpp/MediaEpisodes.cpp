#include "MediaEpisodes.h"
#include <QVariant>
#include "SettingsManager.h"

MediaEpisodes::MediaEpisodes(int discIndex, QObject *parent)
    : QObject(parent), m_discNumber(discIndex)
{
}

int MediaEpisodes::seasonNumber() const {
    return m_seasonNumber;
}

void MediaEpisodes::setSeasonNumber(int num) {
    if (m_seasonNumber != num) {
        m_seasonNumber = num;
        emit seasonNumberChanged();
    }
}

QString MediaEpisodes::seasonName() const {
    return m_seasonName;
}

void MediaEpisodes::setSeasonName(const QString &name) {
    if (m_seasonName != name) {
        m_seasonName = name;
        emit seasonNameChanged();
    }
}

QString MediaEpisodes::seriesName() const {
    return m_seriesName;
}

void MediaEpisodes::setSeriesName(const QString &name) {
    if (m_seriesName != name) {
        m_seriesName = name;
        emit seriesNameChanged();
    }
}

int MediaEpisodes::discNumber() const {
    return m_discNumber;
}

QList<Episode> MediaEpisodes::episodes() const {
    return m_episodes;
}

void MediaEpisodes::setEpisodes(const QList<Episode> &episodes) {
    m_episodes = episodes;
    emit episodesUpdated();
}

void MediaEpisodes::updateFinalFileName(Episode &ep) {
    QVariant formatVar = SettingsManager::instance()->getSetting("gen", "episode_format");
    QString formatStr = formatVar.isValid() ? formatVar.toString() : QString("{series} - S{season}E{episode} - {title}");

    if (formatStr.isEmpty()) {
        formatStr = "{series} - S{season}E{episode} - {title}";
    }

    QString filename = formatStr;
    filename.replace("{series}", m_seriesName);
    filename.replace("{season}", QString("%1").arg(m_seasonNumber, 2, 10, QChar('0')));
    filename.replace("{season_raw}", QString::number(m_seasonNumber));
    filename.replace("{episode}", QString("%1").arg(ep.episodeNumber, 2, 10, QChar('0')));
    filename.replace("{episode_raw}", QString::number(ep.episodeNumber));
    filename.replace("{title}", ep.rawTitle);
    filename.replace("{disc}", QString::number(m_discNumber));

    filename.replace(QRegularExpression(R"([<>:"/\|?*])"), "_");
    ep.finalFileName = filename;
}

void MediaEpisodes::setEpisodeRawTitle(int episodeNumber, const QString &newTitle) {
    for (auto &ep : m_episodes) {
        if (ep.episodeNumber == episodeNumber) {
            ep.rawTitle = newTitle;
            updateFinalFileName(ep);
            emit episodesUpdated();
            break;
        }
    }
}

void MediaEpisodes::setEpisodeSelected(int episodeNumber, bool selected) {
    for (auto &ep : m_episodes) {
        if (ep.episodeNumber == episodeNumber) {
            ep.selected = selected;
            emit episodesUpdated();
            break;
        }
    }
}

void MediaEpisodes::addEpisode(int epNum, int titleNum, int pgcNum, const QString &rawTitle, const QString &startTime, const QString &endTime, int startFrame, int endFrame, int chapterIdx) {
    Episode ep;
    ep.episodeNumber = epNum;
    ep.discNumber = m_discNumber;
    ep.sourceTitleNumber = titleNum;
    ep.sourcePgcNumber = pgcNum;
    ep.rawTitle = rawTitle;
    ep.startzeit = startTime;
    ep.endZeit = endTime;
    ep.startframe = startFrame;
    ep.endFrame = endFrame;
    ep.chapterIndex = chapterIdx;
    ep.selected = true;

    updateFinalFileName(ep);
    m_episodes.append(ep);

    emit episodesUpdated();
}

void MediaEpisodes::addEpisode(int epNum, const QString &rawTitle, const QString &startTime, const QString &endTime, int startFrame, int endFrame, int chapterIdx) {
    // Fallback nutzt die Container-Werte für title und pgc
    addEpisode(epNum, sourceTitleNumber, sourcePgcNumber, rawTitle, startTime, endTime, startFrame, endFrame, chapterIdx);
}

void MediaEpisodes::clear() {
    m_episodes.clear();
    emit episodesUpdated();
}