#include "MetadataAggregator.h"
#include <QDebug>
#include <QRegularExpression>

#include "DvdAnalyzer.h"

MetadataAggregator::MetadataAggregator(QObject *parent, bool loadDefaultProviders)
    : QObject(parent)
{
    if (loadDefaultProviders) {
        const QVector<BaseMetadataProvider*> detectedProviders = BaseMetadataProvider::createAllProviders(this);
        for (auto *provider : detectedProviders) {
            addProvider(provider);
        }
    }
}

MetadataAggregator::~MetadataAggregator() {
}

void MetadataAggregator::addProvider(BaseMetadataProvider *provider) {
    if (!provider) return;
    if (m_slaveProviders.contains(provider) || m_aiProvider == provider) return;

    if (!provider->isEnabled()) {
        qDebug() << "[Aggregator] Provider" << provider->providerName() << "ist deaktiviert. Übersprungen.";
        if (provider->parent() == this) {
            provider->deleteLater();
        }
        return;
    }

    if (provider->providerName().contains("AI", Qt::CaseInsensitive) ||
        provider->providerName().contains("Master", Qt::CaseInsensitive) ||
        provider->providerName().contains("OCR", Qt::CaseInsensitive)) {

        m_aiProvider = provider;
        qDebug() << "[Aggregator] Aktiver Master-Provider registriert:" << provider->providerName();
    } else {
        m_slaveProviders.append(provider);
        qDebug() << "[Aggregator] Slave-Provider registriert:" << provider->providerName();
    }

    connect(provider, &BaseMetadataProvider::resultReadyForSearch,
            this, [this, provider](quint64 generation, const MediaMetadata &metadata) {
                handleProviderResult(provider, generation, metadata);
            });
    connect(provider, &BaseMetadataProvider::errorOccurredForSearch,
            this, [this, provider](quint64 generation, const QString &errorString) {
                handleProviderError(provider, generation, errorString);
            });
    connect(provider, &BaseMetadataProvider::resultReady,
            this, [this, provider](const MediaMetadata &metadata) {
                if (!provider->usesGenerationGuardedResults()) {
                    handleProviderResult(provider, provider->searchGeneration(), metadata);
                }
            });
    connect(provider, &BaseMetadataProvider::errorOccurred,
            this, [this, provider](const QString &errorString) {
                if (!provider->usesGenerationGuardedResults()) {
                    handleProviderError(provider, provider->searchGeneration(), errorString);
                }
            });
}

void MetadataAggregator::clearProviders() {
    const QList<BaseMetadataProvider*> providers = m_slaveProviders;
    m_slaveProviders.clear();
    for (BaseMetadataProvider *provider : providers) {
        if (provider) {
            provider->cancelActiveSearch();
            if (provider->parent() == this) {
                provider->deleteLater();
            }
        }
    }
    if (m_aiProvider) {
        m_aiProvider->cancelActiveSearch();
        if (m_aiProvider->parent() == this) {
            m_aiProvider->deleteLater();
        }
        m_aiProvider = nullptr;
    }
    reset();
}

void MetadataAggregator::searchMedia(const QString &rawQuery, bool isSeries) {
    m_isSeriesMode = isSeries;

    QString cleanHint = DvdAnalyzer::cleanMediaTitle(rawQuery).trimmed();
    if (cleanHint.isEmpty()) {
        cleanHint = rawQuery.trimmed();
    }

    if (cleanHint.isEmpty()) {
        reset();
        emit searchFailed("Titel darf nicht leer sein.");
        return;
    }

    MediaMetadata master;
    master.providerName = "Automatic-Master";
    master.title = cleanHint;
    master.isSeries = isSeries;

    emit suggestTitleRequested(cleanHint);
    startSearch(master);
}

void MetadataAggregator::searchManual(const QString &manualTitle, bool isSeries) {
    m_isSeriesMode = isSeries;

    const QString trimmedTitle = manualTitle.trimmed();
    if (trimmedTitle.isEmpty()) {
        reset();
        emit searchFailed("Titel darf nicht leer sein.");
        return;
    }

    MediaMetadata manualMaster;
    manualMaster.providerName = "Manual-Master";
    manualMaster.title = trimmedTitle;
    manualMaster.isSeries = isSeries;

    startSearch(manualMaster);
}

void MetadataAggregator::startSearch(const MediaMetadata &masterMeta) {
    ++m_searchGeneration;
    if (m_searchGeneration == 0) {
        ++m_searchGeneration;
    }

    m_uiCandidates.clear();
    m_collectedSlaveResults.clear();
    m_respondedProviders.clear();
    m_receivedSlaveResponses = 0;
    m_expectedSlaveResponses = m_slaveProviders.size();
    m_waitingForAi = false;
    m_evaluationDone = false;

    m_masterMetadata = masterMeta;
    m_aggregatedMetadata = masterMeta;
    m_aggregatedMetadata.providerName = "Aggregator (Kombiniert)";
    m_activeMetadata = m_aggregatedMetadata;

    emit metadataCandidatesChanged();

    if (m_slaveProviders.isEmpty()) {
        m_evaluationDone = true;
        emit candidatesAvailable(QVariantList());
        emit metadataChanged();
        emit bestMetadataSelected(m_activeMetadata);
        return;
    }

    executeSlaveSearch(masterMeta);
}

void MetadataAggregator::onProviderResultReady(const MediaMetadata &metadata) {
    auto *provider = qobject_cast<BaseMetadataProvider*>(sender());
    if (provider) {
        handleProviderResult(provider, provider->searchGeneration(), metadata);
    }
}

void MetadataAggregator::onProviderError(const QString &errorString) {
    auto *provider = qobject_cast<BaseMetadataProvider*>(sender());
    if (provider) {
        handleProviderError(provider, provider->searchGeneration(), errorString);
    }
}

void MetadataAggregator::handleProviderResult(BaseMetadataProvider *provider, quint64 generation, const MediaMetadata &metadata) {
    if (!provider || generation != m_searchGeneration || m_evaluationDone) return;
    if (!m_slaveProviders.contains(provider) || m_respondedProviders.contains(provider)) return;

    m_respondedProviders.insert(provider);
    m_receivedSlaveResponses++;
    m_collectedSlaveResults.append(metadata);

    qDebug() << "\n[Aggregator] --- SLAVE ANTWORT:" << metadata.providerName.toUpper() << "---";
    qDebug() << "[Aggregator] Gefundener Titel :" << metadata.title;
    qDebug() << "[Aggregator] Jahr             :" << metadata.releaseDate;

    if (m_receivedSlaveResponses >= m_expectedSlaveResponses) {
        evaluateResults();
    }
}

void MetadataAggregator::handleProviderError(BaseMetadataProvider *provider, quint64 generation, const QString &errorString) {
    if (!provider || generation != m_searchGeneration || m_evaluationDone) return;
    if (!m_slaveProviders.contains(provider) || m_respondedProviders.contains(provider)) return;

    m_respondedProviders.insert(provider);
    m_receivedSlaveResponses++;
    qDebug() << "[Aggregator] Slave-Provider-Fehler / Endstand erreicht:" << errorString;

    if (m_receivedSlaveResponses >= m_expectedSlaveResponses) {
        evaluateResults();
    }
}

void MetadataAggregator::executeSlaveSearch(const MediaMetadata &masterMeta) {
    for (auto *provider : m_slaveProviders) {
        if (provider) {
            provider->startSearchWithMaster(masterMeta, m_searchGeneration);
        }
    }
}

int MetadataAggregator::calculateScore(const MediaMetadata &meta) const {
    int score = 0;
    if (!meta.title.isEmpty()) score += 10;
    if (!meta.synopsis.isEmpty()) score += 5;
    if (!meta.coverArtUrl.isEmpty()) score += 3;
    if (!meta.releaseDate.isEmpty()) score += 2;
    if (meta.providerName == "TMDb") score += 2;
    return score;
}

void MetadataAggregator::evaluateResults() {
    if (m_evaluationDone) return;
    m_evaluationDone = true;

    m_uiCandidates.clear();
    QVariantList qmlList;

    qDebug() << "\n[Aggregator] Führe Datenanreicherung (Enrichment) & Episoden-Aggregation durch...";

    // Der aktuelle Aggregator-Master enthält den Suchtitel und ggf. Benutzereingaben.
    MediaMetadata enriched = m_aggregatedMetadata;
    enriched.providerName = "Aggregator (Kombiniert)";

    for (const auto &meta : m_collectedSlaveResults) {
        if (meta.title.isEmpty()) continue;
        m_uiCandidates.append(meta);

        if (enriched.title.isEmpty() && !meta.title.isEmpty()) enriched.title = meta.title;
        if (enriched.subTitle.isEmpty() && !meta.subTitle.isEmpty()) enriched.subTitle = meta.subTitle;
        if (enriched.originalTitle.isEmpty() && !meta.originalTitle.isEmpty()) enriched.originalTitle = meta.originalTitle;
        if (enriched.synopsis.isEmpty() && !meta.synopsis.isEmpty()) enriched.synopsis = meta.synopsis;
        if (enriched.releaseDate.isEmpty() && !meta.releaseDate.isEmpty()) enriched.releaseDate = meta.releaseDate;
        if (enriched.studio.isEmpty() && !meta.studio.isEmpty()) enriched.studio = meta.studio;
        if (enriched.genre.isEmpty() && !meta.genre.isEmpty()) enriched.genre = meta.genre;
        if (enriched.country.isEmpty() && !meta.country.isEmpty()) enriched.country = meta.country;
        if (enriched.coverData.isEmpty() && !meta.coverData.isEmpty()) enriched.coverData = meta.coverData;
        if (!enriched.isSeries && meta.isSeries) enriched.isSeries = meta.isSeries;

        if (meta.providerName.contains("Fernsehserien", Qt::CaseInsensitive) && !meta.episodes.isEmpty()) {
            enriched.episodes = meta.episodes;
            qDebug() << "[Aggregator] Fernsehserien.de Episoden bevorzugt übernommen. Anzahl Episoden:" << enriched.episodes.size();
        } else if (enriched.episodes.isEmpty() && !meta.episodes.isEmpty()) {
            enriched.episodes = meta.episodes;
            qDebug() << "[Aggregator] Episoden erfolgreich aggregiert. Anzahl Staffeln/Episoden:" << enriched.episodes.size();
        }

        const QString yearStr = meta.releaseDate.isEmpty() ? "????" : meta.releaseDate.left(4);
        QVariantMap map;
        map["label"] = QString("%1: \"%2\" (%3)").arg(meta.providerName, meta.title, yearStr);
        map["title"] = meta.title;
        qmlList.append(map);
    }

    m_aggregatedMetadata = enriched;
    m_activeMetadata = m_aggregatedMetadata;

    emit candidatesAvailable(qmlList);
    emit metadataChanged();
    emit bestMetadataSelected(m_activeMetadata);

    if (!m_uiCandidates.isEmpty() && !m_uiCandidates.first().title.isEmpty()) {
        emit suggestTitleRequested(m_uiCandidates.first().title);
    }
}

void MetadataAggregator::reset() {
    ++m_searchGeneration;
    if (m_searchGeneration == 0) {
        ++m_searchGeneration;
    }

    for (BaseMetadataProvider *provider : std::as_const(m_slaveProviders)) {
        if (provider) {
            provider->cancelActiveSearch();
        }
    }
    if (m_aiProvider) {
        m_aiProvider->cancelActiveSearch();
    }

    m_masterMetadata = MediaMetadata();
    m_aggregatedMetadata = MediaMetadata();
    m_activeMetadata = MediaMetadata();
    m_uiCandidates.clear();
    m_collectedSlaveResults.clear();
    m_respondedProviders.clear();
    m_waitingForAi = false;
    m_expectedSlaveResponses = 0;
    m_receivedSlaveResponses = 0;
    m_isSeriesMode = false;
    m_evaluationDone = true;

    emit candidatesAvailable(QVariantList());
    emit metadataCandidatesChanged();
    emit metadataChanged();
}

void MetadataAggregator::setActiveCandidate(int index) {
    if (index < 0 || index >= m_uiCandidates.size()) return;
    m_activeMetadata = m_uiCandidates[index];
    emit metadataChanged();
}

MediaMetadata MetadataAggregator::getCandidateMetadata(int index) const {
    if (index >= 0 && index < m_uiCandidates.size()) {
        return m_uiCandidates[index];
    }
    return MediaMetadata();
}

bool MetadataAggregator::isSameMedia(const MediaMetadata &base, const MediaMetadata &other) const {
    QString yearBase = base.releaseDate.left(4);
    QString yearOther = other.releaseDate.left(4);

    if (!yearBase.isEmpty() && !yearOther.isEmpty() && yearBase != yearOther) {
        return false;
    }

    auto normalize = [](QString t) {
        t = t.toLower();
        t.replace("ß", "ss");
        t.replace(QRegularExpression("[^a-z0-9]"), "");
        return t;
    };

    QString normBase = normalize(base.title);
    QString normOther = normalize(other.title);

    return (normBase.contains(normOther) || normOther.contains(normBase));
}

QVariantList MetadataAggregator::uiCandidatesVariant() const {
    QVariantList qmlList;

    for (const auto &meta : m_uiCandidates) {
        if (meta.providerName.contains("AI") || meta.providerName.contains("Master") || meta.providerName.contains("OCR") || meta.providerName.contains("Manual")) {
            continue;
        }

        QString yearStr = meta.releaseDate.isEmpty() ? "????" : meta.releaseDate.left(4);
        QVariantMap map;
        map["label"] = QString("%1: \"%2\" (%3)").arg(meta.providerName, meta.title, yearStr);
        map["title"] = meta.title;
        qmlList.append(map);
    }

    return qmlList;
}

void MetadataAggregator::overrideActiveTitle(const QString &title) {
    m_aggregatedMetadata.title = title;
    m_activeMetadata = m_aggregatedMetadata;
    qDebug() << "[Aggregator] Aggregierter Titel manuell überschrieben zu:" << title;
}

void MetadataAggregator::overrideAggregatedMetadata(const MediaMetadata &meta) {
    m_aggregatedMetadata = meta;
    m_activeMetadata = m_aggregatedMetadata;
    emit metadataChanged();
}