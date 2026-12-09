#include "MetadataManager.h"
#include "../cpp/metadata/MetadataAggregator.h"
#include "MediaJobManager.h"
#include <QDebug>
#include <QSet>
#include <algorithm>

MetadataManager::MetadataManager(MetadataAggregator *aggregator, QObject *parent)
    : QObject(parent), m_aggregator(aggregator)
{
    if (m_aggregator) {
        connect(m_aggregator, &MetadataAggregator::candidatesAvailable,
                this, [this](const QVariantList &/*candidates*/) {
                    emit metadataCandidatesChanged();
                    emit activeMetadataDetailsChanged();
                });

        connect(m_aggregator, &MetadataAggregator::metadataChanged,
                this, [this]() {
                    emit activeMetadataDetailsChanged();
                });

        connect(m_aggregator, &MetadataAggregator::suggestTitleRequested,
                this, [this](const QString &title) {
                    setCurrentTitle(title);
                    emit suggestTitle(title);
                });
    }

    // Wenn sich die Zielstaffel im JobManager ändert, aktualisieren sich auch die Details
    connect(&MediaJobManager::instance(), &MediaJobManager::targetSeasonChanged,
            this, &MetadataManager::activeMetadataDetailsChanged);
    connect(&MediaJobManager::instance(), &MediaJobManager::targetSeasonChanged,
            this, &MetadataManager::refreshSeasonsModel);
    connect(&MediaJobManager::instance(), &MediaJobManager::metadataChanged,
            this, &MetadataManager::refreshSeasonsModel);
    connect(&MediaJobManager::instance(), &MediaJobManager::mediaEpisodesChanged,
            this, &MetadataManager::refreshSeasonsModel);
    connect(&MediaJobManager::instance(), &MediaJobManager::episodesChanged,
            this, &MetadataManager::refreshSeasonsModel);
    connect(this, &MetadataManager::activeMetadataDetailsChanged,
            this, &MetadataManager::refreshSeasonsModel);

    refreshSeasonsModel();
}

void MetadataManager::refreshSeasonsModel() {
    QSet<int> seasons;
    if (m_aggregator) {
        const MediaMetadata metadata = m_aggregator->getAggregatedMetadata();
        for (const EpisodeMetadata &episode : metadata.episodes) {
            if (episode.seasonNumber > 0) {
                seasons.insert(episode.seasonNumber);
            }
        }
    }

    const MediaMetadata jobMetadata = MediaJobManager::instance().metadata();
    for (const EpisodeMetadata &episode : jobMetadata.episodes) {
        if (episode.seasonNumber > 0) {
            seasons.insert(episode.seasonNumber);
        }
    }

    const QList<MediaEpisodes*> episodeContainers = MediaJobManager::instance().mediaEpisodes();
    for (MediaEpisodes *container : episodeContainers) {
        if (container && container->seasonNumber() > 0) {
            seasons.insert(container->seasonNumber());
        }
    }

    QList<int> sortedSeasons = seasons.values();
    std::sort(sortedSeasons.begin(), sortedSeasons.end());

    QVariantList model;
    model.reserve(sortedSeasons.size());
    for (int season : sortedSeasons) {
        model.append(QString::number(season));
    }

    if (model != m_seasonsModel) {
        m_seasonsModel = model;
        emit seasonsModelChanged();
    }
}

QVariantList MetadataManager::getMetadataCandidates() const {
    if (m_aggregator) {
        return m_aggregator->uiCandidatesVariant();
    }
    return QVariantList();
}

void MetadataManager::selectMetadataCandidate(int index) {
    if (m_aggregator) {
        m_aggregator->setActiveCandidate(index);
        emit activeMetadataDetailsChanged();
    }
}

void MetadataManager::retryMetadataSearch(const QString &title, bool isSeries) {
    qDebug() << "[MetadataManager] Manuelle Suche ausgelöst für Titel:" << title;
    if (m_aggregator) {
        m_aggregator->searchManual(title, isSeries);
    }
}

void MetadataManager::searchMetadataWithPreference(const QString &title, const QString &preferredProvider) {
    qDebug() << "[MetadataManager] Suche mit Präferenz (" << preferredProvider << ") für Titel:" << title;
    if (m_aggregator) {
        m_aggregator->searchManual(title, false);
    }
}

void MetadataManager::updateActiveMetadataTitle(const QString &title) {
    if (m_aggregator) {
        m_aggregator->overrideActiveTitle(title);
        emit activeMetadataDetailsChanged();
    }
}

QVariantList MetadataManager::metadataProvidersModel() const {
    QVariantList list;
    if (!m_aggregator) return list;

    QVariantList candidates = m_aggregator->uiCandidatesVariant();

    QVariantMap aggregatorMap;
    aggregatorMap["label"] = "Aggregator (Kombiniert)";
    aggregatorMap["hasResults"] = !candidates.isEmpty();
    aggregatorMap["candidateIndex"] = -1;
    list.append(aggregatorMap);

    for (int i = 0; i < candidates.size(); ++i) {
        QVariantMap cand = candidates[i].toMap();
        cand["hasResults"] = true;
        cand["candidateIndex"] = i;
        list.append(cand);
    }

    return list;
}

QVariantMap MetadataManager::activeMetadataDetails() const {
    QVariantMap details;
    if (!m_aggregator) return details;

    QVariantList modelList = metadataProvidersModel();

    if (m_selectedProviderIndex < 0 || m_selectedProviderIndex >= modelList.size()) {
        const_cast<MetadataManager*>(this)->m_selectedProviderIndex = 0;
    }

    if (m_selectedProviderIndex >= modelList.size()) return details;

    QVariantMap selectedItem = modelList[m_selectedProviderIndex].toMap();
    int candidateIdx = selectedItem.contains("candidateIndex") ? selectedItem["candidateIndex"].toInt() : -1;

    MediaMetadata meta;
    bool isEditable = false;

    if (m_selectedProviderIndex == 0) {
        // Aggregator (Kombiniert): Holt die angereicherten Master-Daten inkl. User-Eingaben
        meta = m_aggregator->getAggregatedMetadata();
        isEditable = true;
    }
    else if (candidateIdx >= 0) {
        // Einzelner Provider: Holt die Rohdaten des jeweiligen Kandidaten (schreibgeschützt)
        meta = m_aggregator->getCandidateMetadata(candidateIdx);
        isEditable = false;
    }

    details["editable"] = isEditable;

    // Allgemeine Metadatenfelder
    details["Titel"] = meta.title;
    details["Untertitel"] = meta.subTitle;
    details["Originaltitel"] = meta.originalTitle;
    details["Jahr"] = meta.releaseDate;
    details["Studio"] = meta.studio;
    details["Genre"] = meta.genre;
    details["Beschreibung"] = meta.synopsis;

    // Jede Episode der gewählten Zielstaffel erhält eine eigene, direkt editierbare Zeile in der ListView
    int targetSeason = MediaJobManager::instance().targetSeason();
    for (const auto &ep : meta.episodes) {
        if (ep.seasonNumber == targetSeason) {
            QString fieldName = QString("Staffel %1, Ep. %2")
            .arg(targetSeason)
                .arg(ep.episodeNumber, 2, 10, QChar('0'));
            details[fieldName] = ep.title;
        }
    }

    if (!meta.coverData.isEmpty()) {
        details["Cover"] = QString::fromUtf8(meta.coverData.toBase64());
    } else {
        details["Cover"] = "";
    }

    return details;
}

void MetadataManager::selectProvider(int index) {
    m_selectedProviderIndex = index;
    emit activeMetadataDetailsChanged();
}

void MetadataManager::updateAggregatorField(const QString &fieldName, const QString &value) {
    if (m_selectedProviderIndex == 0 && m_aggregator) {
        MediaMetadata meta = m_aggregator->getAggregatedMetadata();

        if (fieldName == "Titel") {
            meta.title = value;
            m_aggregator->overrideActiveTitle(value);
        } else if (fieldName == "Untertitel") {
            meta.subTitle = value;
        } else if (fieldName == "Originaltitel") {
            meta.originalTitle = value;
        } else if (fieldName == "Jahr") {
            meta.releaseDate = value;
        } else if (fieldName == "Studio") {
            meta.studio = value;
        } else if (fieldName == "Genre") {
            meta.genre = value;
        } else if (fieldName == "Beschreibung") {
            meta.synopsis = value;
        } else if (fieldName.startsWith("Staffel ")) {
            // Einzelne Episode direkt in der MediaMetadata-Struktur aktualisieren
            int targetSeason = MediaJobManager::instance().targetSeason();
            int epNum = -1;
            int epIdx = fieldName.indexOf("Ep. ");
            if (epIdx != -1) {
                epNum = fieldName.mid(epIdx + 4).trimmed().toInt();
            }

            if (epNum != -1) {
                for (auto &ep : meta.episodes) {
                    if (ep.seasonNumber == targetSeason && ep.episodeNumber == epNum) {
                        ep.title = value;
                        break;
                    }
                }
            }
        }

        m_aggregator->overrideAggregatedMetadata(meta);
        emit activeMetadataDetailsChanged();
    }
}

QString MetadataManager::currentTitle() const {
    return m_currentTitle;
}

void MetadataManager::setCurrentTitle(const QString &title) {
    if (m_currentTitle != title) {
        m_currentTitle = title;
        emit currentTitleChanged();
    }
}

QStringList MetadataManager::availableTitles() const {
    return m_availableTitles;
}

void MetadataManager::setAvailableTitles(const QStringList &titles) {
    if (m_availableTitles != titles) {
        m_availableTitles = titles;
        emit availableTitlesChanged();
    }
}

void MetadataManager::selectTitleIndex(int index) {
    if (index >= 0 && index < m_availableTitles.size()) {
        setCurrentTitle(m_availableTitles[index]);
        retryMetadataSearch(m_currentTitle, false);
    }
}