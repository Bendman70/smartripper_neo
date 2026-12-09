#include "ChapterDbProvider.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QDebug>
#include "SettingsManager.h"

ChapterDbProvider::ChapterDbProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this))
{
}

void ChapterDbProvider::search(const QString &query, bool isSeries) {
    m_isCurrentSeries = isSeries;
    const quint64 generation = searchGeneration();
    qDebug() << "[ChapterDbProvider] Starte Suche für:" << query;

    // Beispiel-URL für ChapterDB
    QString apiUrl = "https://api.chapterdb.org/search";

    QUrl url(apiUrl);
    QUrlQuery urlQuery;
    urlQuery.addQueryItem("title", query);
    url.setQuery(urlQuery);

    QNetworkRequest request = createRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_manager->get(request);
    trackReply(reply, generation);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onNetworkReplyFinished(reply);
    });
}

void ChapterDbProvider::onNetworkReplyFinished(QNetworkReply *reply) {
    if (!isReplyCurrent(reply)) {
        if (reply) reply->deleteLater();
        return;
    }
    const quint64 generation = generationForReply(reply);
    reply->deleteLater();

    MediaMetadata meta;
    meta.providerName = providerName();
    meta.isSeries = m_isCurrentSeries;

    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[ChapterDbProvider] Netzwerkfehler/Host nicht gefunden in Stufe" << m_cascadeStep << ":" << reply->errorString();

        // Bei Netzwerkfehlern (oder wenn der Host fehlt) direkt die nächste Kaskadenstufe versuchen,
        // falls noch Stufen übrig sind, ansonsten sauber beenden.
        m_cascadeStep++;
        if (m_cascadeStep < m_cascadeQueries.size()) {
            executeNextCascadeStep();
        } else {
            publishError(reply->errorString(), generation);
        }
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isObject()) {
        QJsonObject root = doc.object();

        // Beispiel: Wenn ein Titel vorhanden ist, übernehmen wir ihn
        if (root.contains("title") && !root["title"].toString().isEmpty()) {
            meta.title = root["title"].toString();
            qDebug() << "[ChapterDbProvider] Treffer gefunden:" << meta.title;
            publishResult(meta, generation);
            return;
        }
    }

    // Wenn kein gültiges Ergebnis im JSON gefunden wurde -> Nächste Kaskadenstufe versuchen
    qWarning() << "[ChapterDbProvider] Keine Treffer in Kaskadenstufe" << m_cascadeStep << ". Versuche nächste Stufe...";
    m_cascadeStep++;
    if (m_cascadeStep < m_cascadeQueries.size()) {
        executeNextCascadeStep();
    } else {
        publishError(QStringLiteral("ChapterDb: Keine Treffer."), generation);
    }
}

// Automatische Registrierung für die Factory
REGISTER_METADATA_PROVIDER(ChapterDbProvider)