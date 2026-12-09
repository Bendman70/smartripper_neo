#include "BaseMetadataProvider.h"
#include <QRegularExpression>
#include <QDebug>
#include <QNetworkReply>

BaseMetadataProvider::BaseMetadataProvider(QObject *parent)
    : QObject(parent) {}

void BaseMetadataProvider::searchWithMaster(const MediaMetadata &masterMeta) {
    if (!m_generationContextPrepared) {
        startSearchWithMaster(masterMeta, m_searchGeneration + 1);
        return;
    }

    m_masterMeta = masterMeta;
    m_isCurrentSeries = masterMeta.isSeries;
    m_cascadeQueries = generateCascadeQueries(masterMeta);
    m_cascadeStep = 0;
    executeNextCascadeStep();
}

void BaseMetadataProvider::startSearchWithMaster(const MediaMetadata &masterMeta, quint64 generation) {
    cancelActiveSearch();
    m_searchGeneration = generation;
    m_generationContextPrepared = true;
    searchWithMaster(masterMeta);
    m_generationContextPrepared = false;
}

void BaseMetadataProvider::cancelActiveSearch() {
    ++m_searchGeneration;

    const QList<QPointer<QNetworkReply>> replies = m_activeReplies;
    m_activeReplies.clear();
    for (const QPointer<QNetworkReply> &reply : replies) {
        if (reply) {
            disconnect(reply, nullptr, this, nullptr);
            reply->abort();
            reply->deleteLater();
        }
    }

    m_cascadeQueries.clear();
    m_cascadeStep = 0;
    resetSearchState();
}

void BaseMetadataProvider::resetSearchState() {
}

QNetworkReply* BaseMetadataProvider::trackReply(QNetworkReply *reply, quint64 generation) {
    if (!reply) {
        return nullptr;
    }
    reply->setProperty("smartripper_search_generation", QVariant::fromValue<qulonglong>(generation));
    m_activeReplies.append(QPointer<QNetworkReply>(reply));
    return reply;
}

quint64 BaseMetadataProvider::generationForReply(QNetworkReply *reply) const {
    if (!reply) {
        return 0;
    }
    const QVariant value = reply->property("smartripper_search_generation");
    return value.isValid() ? value.toULongLong() : m_searchGeneration;
}

bool BaseMetadataProvider::isReplyCurrent(QNetworkReply *reply) const {
    return reply && isCurrentSearch(generationForReply(reply));
}

void BaseMetadataProvider::publishResult(const MediaMetadata &metadata, quint64 generation) {
    if (!isCurrentSearch(generation)) {
        return;
    }
    m_usesGenerationGuardedResults = true;
    emit resultReadyForSearch(generation, metadata);
    emit resultReady(metadata);
}

void BaseMetadataProvider::publishError(const QString &errorString, quint64 generation) {
    if (!isCurrentSearch(generation)) {
        return;
    }
    m_usesGenerationGuardedResults = true;
    emit errorOccurredForSearch(generation, errorString);
    emit errorOccurred(errorString);
}

QNetworkRequest BaseMetadataProvider::createRequest(const QUrl &url) const {
    QNetworkRequest request(url);
    request.setTransferTimeout(5000);
    return request;
}

QStringList BaseMetadataProvider::generateCascadeQueries(const MediaMetadata &masterMeta) const {
    QString title = masterMeta.title.trimmed();
    QString year = masterMeta.releaseDate.left(4);
    QStringList queries;

    if (title.isEmpty()) return queries;

    // Titel ohne führende Artikel (Deutsch & Englisch) ermitteln
    QString titleNoArticle = title;
    titleNoArticle.remove(QRegularExpression("^(Der|Die|Das|The)\\s+", QRegularExpression::CaseInsensitiveOption));
    titleNoArticle = titleNoArticle.trimmed();

    // Stufe 0: Voller Titel + Jahr
    if (!year.isEmpty()) {
        queries.append(title + " " + year);
    }

    // Stufe 1: Nur reiner Titel
    queries.append(title);

    // Stufe 2: Titel ohne Artikel + Jahr (nur falls sich der Titel geändert hat)
    if (titleNoArticle != title && !titleNoArticle.isEmpty()) {
        if (!year.isEmpty()) {
            queries.append(titleNoArticle + " " + year);
        }
        // Stufe 3: Nur Titel ohne Artikel
        queries.append(titleNoArticle);
    }

    // Duplikate herausfiltern
    QStringList uniqueQueries;
    for (const QString &q : queries) {
        if (!uniqueQueries.contains(q, Qt::CaseInsensitive)) {
            uniqueQueries.append(q);
        }
    }

    return uniqueQueries;
}

void BaseMetadataProvider::executeNextCascadeStep() {
    if (m_cascadeStep < m_cascadeQueries.size()) {
        QString query = m_cascadeQueries.at(m_cascadeStep);
        qDebug() << "[" << providerName() << "] Starte autonome Kaskadenstufe" << m_cascadeStep << "mit Query:" << query;
        search(query, m_isCurrentSeries);
    } else {
        qWarning() << "[" << providerName() << "] Alle Kaskadenstufen erfolglos.";
        publishError(providerName() + ": Keine Treffer nach allen Kaskadenstufen.", m_searchGeneration);
    }
}

QVector<BaseMetadataProvider::CreatorFunc>& BaseMetadataProvider::registry() {
    static QVector<CreatorFunc> inst;
    return inst;
}

QVector<BaseMetadataProvider*> BaseMetadataProvider::createAllProviders(QObject *parent) {
    QVector<BaseMetadataProvider*> providers;
    for (const auto &creator : registry()) {
        if (creator) {
            providers.append(creator(parent));
        }
    }
    return providers;
}

bool BaseMetadataProvider::registerProvider(CreatorFunc creator) {
    registry().append(creator);
    return true;
}