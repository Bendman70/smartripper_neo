#include "BaseMetadataProvider.h"
#include <QRegularExpression>
#include <QDebug>

BaseMetadataProvider::BaseMetadataProvider(QObject *parent)
    : QObject(parent) {}

void BaseMetadataProvider::searchWithMaster(const MediaMetadata &masterMeta) {
    m_masterMeta = masterMeta;
    m_isCurrentSeries = masterMeta.isSeries;
    m_cascadeQueries = generateCascadeQueries(masterMeta);
    m_cascadeStep = 0;
    executeNextCascadeStep();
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
        emit errorOccurred(providerName() + ": Keine Treffer nach allen Kaskadenstufen.");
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