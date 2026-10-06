#include "MetadataAggregator.h"
#include <QDebug>

MetadataAggregator::MetadataAggregator(QObject *parent)
    : QObject(parent)
{
    // Lädt automatisch alle Provider über das Factory-Makro
    QVector<BaseMetadataProvider*> detectedProviders = BaseMetadataProvider::createAllProviders(this);

    for (auto *provider : detectedProviders) {
        addProvider(provider);
    }
}

void MetadataAggregator::addProvider(BaseMetadataProvider *provider) {
    if (!provider) return;

    // Wir prüfen, ob es sich um den AI-Provider handelt (z.B. an Hand des Namens oder Typs)
    if (provider->providerName().contains("AI", Qt::CaseInsensitive) ||
        provider->providerName().contains("Master", Qt::CaseInsensitive)) {

        m_aiProvider = provider;
        qDebug() << "[Aggregator] AI-Provider als Master registriert:" << provider->providerName();
    } else {
        m_slaveProviders.append(provider);
        qDebug() << "[Aggregator] Slave-Provider registriert:" << provider->providerName();
    }

    // Signale verbinden
    connect(provider, &BaseMetadataProvider::resultReady,
            this, &MetadataAggregator::onProviderResultReady);
    connect(provider, &BaseMetadataProvider::errorOccurred,
            this, &MetadataAggregator::onProviderError);
}

void MetadataAggregator::searchMedia(const QString &rawQuery, bool isSeries) {
    m_isSeriesMode = isSeries;
    m_collectedSlaveResults.clear();
    m_receivedSlaveResponses = 0;

    if (!m_aiProvider) {
        qWarning() << "[Aggregator] Kein AI-Provider gefunden! Fallback auf direkte Slave-Suche.";

        // Fallback-Master auf Basis des rohen Strings erstellen
        MediaMetadata fallbackMaster;
        fallbackMaster.providerName = "Fallback-Master";
        fallbackMaster.title = rawQuery;
        fallbackMaster.isSeries = isSeries;

        m_masterMetadata = fallbackMaster;
        executeSlaveSearch(fallbackMaster);
        return;
    }

    qDebug() << "[Aggregator] Schritt 1: Starte AI-Master-Analyse für:" << rawQuery;
    m_waitingForAi = true;

    // Der AI-Provider bekommt den rohen Titel / DVD-Label und bereinigt ihn
    m_aiProvider->search(rawQuery, isSeries);
}

void MetadataAggregator::onProviderResultReady(const MediaMetadata &metadata) {
    // Fall A: Die Antwort kommt vom AI-Master-Provider
    if (m_waitingForAi && (metadata.providerName.contains("AI") || metadata.providerName.contains("Master"))) {
        qDebug() << "[Aggregator] AI-Master-Ergebnis erhalten. Titel:" << metadata.title;
        m_waitingForAi = false;

        // Das ist ab sofort unser unantastbarer Master!
        m_masterMetadata = metadata;

        // Schritt 2 einleiten: Slave-Provider mit dem Master-Objekt versorgen
        executeSlaveSearch(metadata);
        return;
    }

    // Fall B: Eine Antwort von einem Online-Slave-Provider (TMDb, OFDb etc.)
    m_receivedSlaveResponses++;
    m_collectedSlaveResults.append(metadata);

    qDebug() << "[Aggregator] Slave-Antwort erhalten von:" << metadata.providerName;

    if (m_receivedSlaveResponses >= m_expectedSlaveResponses) {
        evaluateResults();
    }
}

void MetadataAggregator::onProviderError(const QString &errorString) {
    if (m_waitingForAi) {
        qWarning() << "[Aggregator] AI-Master fehlgeschlagen:" << errorString;
        m_waitingForAi = false;

        // Fallback: Bei Fehlschlag des AI-Masters nutzen wir den ursprünglichen String als Master
        MediaMetadata emergencyMaster;
        emergencyMaster.providerName = "Emergency-Master";
        emergencyMaster.isSeries = m_isSeriesMode;

        m_masterMetadata = emergencyMaster;
        executeSlaveSearch(emergencyMaster);
        return;
    }

    // Fehler bei Slave-Providern mitzählen (wenn ein Slave nach allen internen Kaskaden aufgibt)
    m_receivedSlaveResponses++;
    qDebug() << "[Aggregator] Slave-Provider-Fehler / Endstand erreicht:" << errorString;

    if (m_receivedSlaveResponses >= m_expectedSlaveResponses) {
        evaluateResults();
    }
}

void MetadataAggregator::executeSlaveSearch(const MediaMetadata &masterMeta) {
    m_expectedSlaveResponses = m_slaveProviders.size();

    if (m_expectedSlaveResponses == 0) {
        // Keine Slaves da, wir geben direkt das Master-Ergebnis zurück
        emit bestMetadataSelected(masterMeta);
        return;
    }

    qDebug() << "[Aggregator] Schritt 2: Starte autonome Slave-Kaskade mit Master-Daten...";

    // Jeder Slave erhält das Master-Objekt und regelt seine Such-Retries völlig autonom
    for (auto *provider : m_slaveProviders) {
        qDebug() << "[Aggregator] Übergebe Master an Slave:" << provider->providerName();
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
    // 1. Wir starten mit dem unantastbaren AI-Master im Gepäck
    MediaMetadata bestMatch = m_masterMetadata;

    qDebug() << "[Aggregator] Führe Smart Merging von" << m_collectedSlaveResults.size() << "Slave-Ergebnissen durch...";

    // 2. Fehlende Felder des AI-Masters mit den besten Daten der Slaves auffüllen
    for (const auto &meta : m_collectedSlaveResults) {
        if (bestMatch.synopsis.isEmpty() && !meta.synopsis.isEmpty()) bestMatch.synopsis = meta.synopsis;
        if (bestMatch.releaseDate.isEmpty() && !meta.releaseDate.isEmpty()) bestMatch.releaseDate = meta.releaseDate;
        if (bestMatch.studio.isEmpty() && !meta.studio.isEmpty()) bestMatch.studio = meta.studio;
        if (bestMatch.genre.isEmpty() && !meta.genre.isEmpty()) bestMatch.genre = meta.genre;
        if (bestMatch.coverArtUrl.isEmpty() && !meta.coverArtUrl.isEmpty()) bestMatch.coverArtUrl = meta.coverArtUrl;

        // Episoden / Kapitel übernehmen, falls beim Master leer
        if (bestMatch.episodes.isEmpty() && !meta.episodes.isEmpty()) {
            bestMatch.episodes = meta.episodes;
        }
    }

    qDebug() << "[Aggregator] Finale angereicherte Metadaten bereit.";
    emit bestMetadataSelected(bestMatch);
}

MediaMetadata MetadataAggregator::getFinalMetadata() const {
    // Wenn die Auswertung schon lief, können wir eine temporäre Auswertung machen
    // oder das Ergebnis direkt berechnen (analog evaluateResults)
    MediaMetadata currentBest = m_masterMetadata;
    for (const auto &meta : m_collectedSlaveResults) {
        if (currentBest.synopsis.isEmpty() && !meta.synopsis.isEmpty()) currentBest.synopsis = meta.synopsis;
        if (currentBest.releaseDate.isEmpty() && !meta.releaseDate.isEmpty()) currentBest.releaseDate = meta.releaseDate;
        if (currentBest.studio.isEmpty() && !meta.studio.isEmpty()) currentBest.studio = meta.studio;
        if (currentBest.genre.isEmpty() && !meta.genre.isEmpty()) currentBest.genre = meta.genre;
        if (currentBest.coverArtUrl.isEmpty() && !meta.coverArtUrl.isEmpty()) currentBest.coverArtUrl = meta.coverArtUrl;
        if (currentBest.episodes.isEmpty() && !meta.episodes.isEmpty()) currentBest.episodes = meta.episodes;
    }
    return currentBest;
}

void MetadataAggregator::reset() {
    m_masterMetadata = MediaMetadata(); // Master-Daten leeren
    m_collectedSlaveResults.clear();    // Gesammelte Slave-Ergebnisse verwerfen
    m_waitingForAi = false;             // AI-Wartestatus aufheben
    m_expectedSlaveResponses = 0;
    m_receivedSlaveResponses = 0;       // Zähler zurücksetzen
    m_isSeriesMode = false;

    qDebug() << "[Aggregator] Wurde komplett zurückgesetzt und ist bereit für eine neue DVD.";
}