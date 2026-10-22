#include "MetadataAggregator.h"
#include <QDebug>
#include <QRegularExpression>

#include "DvdAnalyzer.h"

MetadataAggregator::MetadataAggregator(QObject *parent)
    : QObject(parent)
{
    QVector<BaseMetadataProvider*> detectedProviders = BaseMetadataProvider::createAllProviders(this);

    for (auto *provider : detectedProviders) {
        addProvider(provider);
    }
}

MetadataAggregator::~MetadataAggregator() {
}

void MetadataAggregator::addProvider(BaseMetadataProvider *provider) {
    if (!provider) return;

    if (!provider->isEnabled()) {
        qDebug() << "[Aggregator] Provider" << provider->providerName() << "ist deaktiviert. Übersprungen.";
        provider->deleteLater();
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

    connect(provider, &BaseMetadataProvider::resultReady,
            this, &MetadataAggregator::onProviderResultReady);
    connect(provider, &BaseMetadataProvider::errorOccurred,
            this, &MetadataAggregator::onProviderError);
}

void MetadataAggregator::searchMedia(const QString &rawQuery, bool isSeries) {
    m_isSeriesMode = isSeries;
    m_collectedSlaveResults.clear();
    m_receivedSlaveResponses = 0;
    m_waitingForAi = false;

    QString cleanHint = DvdAnalyzer::cleanMediaTitle(rawQuery);
    if (cleanHint.isEmpty()) {
        cleanHint = rawQuery;
    }

    emit suggestTitleRequested(cleanHint);
}

void MetadataAggregator::searchManual(const QString &manualTitle, bool isSeries) {
    m_isSeriesMode = isSeries;
    m_collectedSlaveResults.clear();
    m_receivedSlaveResponses = 0;
    m_waitingForAi = false;

    QString trimmedTitle = manualTitle.trimmed();
    if (trimmedTitle.isEmpty()) {
        emit searchFailed("Titel darf nicht leer sein.");
        return;
    }

    MediaMetadata manualMaster;
    manualMaster.providerName = "Manual-Master";
    manualMaster.title = trimmedTitle;
    manualMaster.isSeries = isSeries;

    m_masterMetadata = manualMaster;

    // Initialisiere den Aggregator-Master mit dem manuellen Titel, falls noch leer
    if (m_aggregatedMetadata.title.isEmpty()) {
        m_aggregatedMetadata.title = trimmedTitle;
        m_aggregatedMetadata.providerName = "Aggregator (Kombiniert)";
    }

    executeSlaveSearch(manualMaster);
}

void MetadataAggregator::onProviderResultReady(const MediaMetadata &metadata) {
    m_receivedSlaveResponses++;
    m_collectedSlaveResults.append(metadata);

    qDebug() << "\n[Aggregator] --- SLAVE ANTWORT:" << metadata.providerName.toUpper() << "---";
    qDebug() << "[Aggregator] Gefundener Titel :" << metadata.title;
    qDebug() << "[Aggregator] Jahr             :" << metadata.releaseDate;

    if (m_receivedSlaveResponses >= m_expectedSlaveResponses) {
        evaluateResults();
    }
}

void MetadataAggregator::onProviderError(const QString &errorString) {
    m_receivedSlaveResponses++;
    qDebug() << "[Aggregator] Slave-Provider-Fehler / Endstand erreicht:" << errorString;

    if (m_receivedSlaveResponses >= m_expectedSlaveResponses) {
        evaluateResults();
    }
}

void MetadataAggregator::executeSlaveSearch(const MediaMetadata &masterMeta) {
    m_expectedSlaveResponses = m_slaveProviders.size();

    if (m_expectedSlaveResponses == 0) {
        emit bestMetadataSelected(masterMeta);
        return;
    }

    for (auto *provider : m_slaveProviders) {
        provider->searchWithMaster(masterMeta);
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
    m_uiCandidates.clear();
    QVariantList qmlList;

    qDebug() << "\n[Aggregator] Führe Datenanreicherung (Enrichment) & Episoden-Aggregation durch...";

    // Bestehende User-Eingaben im Aggregator-Master sichern
    QString userTitle = m_aggregatedMetadata.title;
    QString userSubTitle = m_aggregatedMetadata.subTitle;
    QString userOrigTitle = m_aggregatedMetadata.originalTitle;
    QString userSynopsis = m_aggregatedMetadata.synopsis;
    QString userReleaseDate = m_aggregatedMetadata.releaseDate;
    QString userStudio = m_aggregatedMetadata.studio;
    QString userGenre = m_aggregatedMetadata.genre;
    QString userCountry = m_aggregatedMetadata.country;
    QByteArray userCover = m_aggregatedMetadata.coverData;
    QList<EpisodeMetadata> userEpisodes = m_aggregatedMetadata.episodes; // Gespeicherte Episoden sichern

    MediaMetadata enriched = m_aggregatedMetadata;
    enriched.providerName = "Aggregator (Kombiniert)";

    for (const auto &meta : m_collectedSlaveResults) {
        if (meta.title.isEmpty()) continue;
        m_uiCandidates.append(meta);

        // Enrichment: Felder durch Provider anreichern, User-Eingaben nicht überschreiben
        if (enriched.title.isEmpty() && !meta.title.isEmpty()) enriched.title = meta.title;
        if (enriched.subTitle.isEmpty() && !meta.subTitle.isEmpty()) enriched.subTitle = meta.subTitle;
        if (enriched.originalTitle.isEmpty() && !meta.originalTitle.isEmpty()) enriched.originalTitle = meta.originalTitle;
        if (enriched.synopsis.isEmpty() && !meta.synopsis.isEmpty()) enriched.synopsis = meta.synopsis;
        if (enriched.releaseDate.isEmpty() && !meta.releaseDate.isEmpty()) enriched.releaseDate = meta.releaseDate;
        if (enriched.studio.isEmpty() && !meta.studio.isEmpty()) enriched.studio = meta.studio;
        if (enriched.genre.isEmpty() && !meta.genre.isEmpty()) enriched.genre = meta.genre;
        if (enriched.country.isEmpty() && !meta.country.isEmpty()) enriched.country = meta.country;
        if (enriched.coverData.isEmpty() && !meta.coverData.isEmpty()) enriched.coverData = meta.coverData;
        if (enriched.isSeries == false && meta.isSeries) enriched.isSeries = meta.isSeries;

        // Episoden-Aggregation: Bevorzuge Provider wie "Fernsehserien.de", ansonsten erste verfügbare übernehmen
        if (meta.providerName.contains("Fernsehserien", Qt::CaseInsensitive) && !meta.episodes.isEmpty()) {
            enriched.episodes = meta.episodes;
            qDebug() << "[Aggregator] Fernsehserien.de Episoden bevorzugt übernommen. Anzahl Episoden:" << enriched.episodes.size();
        } else if (enriched.episodes.isEmpty() && !meta.episodes.isEmpty()) {
            enriched.episodes = meta.episodes;
            qDebug() << "[Aggregator] Episoden erfolgreich aggregiert. Anzahl Staffeln/Episoden:" << enriched.episodes.size();
        }

        QString yearStr = meta.releaseDate.isEmpty() ? "????" : meta.releaseDate.left(4);
        QVariantMap map;
        map["label"] = QString("%1: \"%2\" (%3)").arg(meta.providerName, meta.title, yearStr);
        map["title"] = meta.title;
        qmlList.append(map);
    }

    // Vorherige User-Eingaben und Episoden wiederherstellen / priorisieren
    if (!userTitle.isEmpty()) enriched.title = userTitle;
    if (!userSubTitle.isEmpty()) enriched.subTitle = userSubTitle;
    if (!userOrigTitle.isEmpty()) enriched.originalTitle = userOrigTitle;
    if (!userSynopsis.isEmpty()) enriched.synopsis = userSynopsis;
    if (!userReleaseDate.isEmpty()) enriched.releaseDate = userReleaseDate;
    if (!userStudio.isEmpty()) enriched.studio = userStudio;
    if (!userGenre.isEmpty()) enriched.genre = userGenre;
    if (!userCountry.isEmpty()) enriched.country = userCountry;
    if (!userCover.isEmpty()) enriched.coverData = userCover;
    if (!userEpisodes.isEmpty()) enriched.episodes = userEpisodes;

    m_aggregatedMetadata = enriched;
    m_activeMetadata = m_aggregatedMetadata;

    emit candidatesAvailable(qmlList);

    if (!m_uiCandidates.isEmpty() && !m_uiCandidates.first().title.isEmpty()) {
        emit suggestTitleRequested(m_uiCandidates.first().title);
    }
}

void MetadataAggregator::reset() {
    m_masterMetadata = MediaMetadata();
    m_aggregatedMetadata = MediaMetadata();
    m_collectedSlaveResults.clear();
    m_waitingForAi = false;
    m_expectedSlaveResponses = 0;
    m_receivedSlaveResponses = 0;
    m_isSeriesMode = false;
}

void MetadataAggregator::setActiveCandidate(int index) {
    if (index < 0 || index >= m_uiCandidates.size()) return;
    m_activeMetadata = m_uiCandidates[index];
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
}