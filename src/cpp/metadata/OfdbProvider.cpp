#include "OfdbProvider.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

OfdbProvider::OfdbProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this)) {
}

void OfdbProvider::searchWithMaster(const MediaMetadata &masterMeta) {
    m_masterMeta = masterMeta;
    m_cascadeStep = 0;
    executeCurrentStep();
}

void OfdbProvider::executeCurrentStep() {
    QString query;

    switch (m_cascadeStep) {
    case 0:
        query = m_masterMeta.title;
        if (!m_masterMeta.releaseDate.isEmpty()) {
            query += " " + m_masterMeta.releaseDate.left(4);
        }
        break;

    case 1:
        query = m_masterMeta.title; // Nur reiner Titel als Fallback
        break;

    default:
        qWarning() << "[OfdbProvider] Alle Kaskadenstufen für" << m_masterMeta.title << "erfolglos.";
        emit errorOccurred("OFDb: Keine Treffer nach allen Kaskadenstufen.");
        return;
    }

    qDebug() << "[OfdbProvider] Starte autonome Kaskadenstufe" << m_cascadeStep << "mit Query:" << query;
    search(query, m_masterMeta.isSeries);
}

void OfdbProvider::search(const QString &query, bool isSeries) {
    m_isCurrentSearchSeries = isSeries;

    // OFDb.cc JSON:API Endpunkt
    QUrl url("https://ofdb.cc/api/node/movie");
    QUrlQuery q;
    q.addQueryItem("filter[title]", query);
    url.setQuery(q);

    QNetworkRequest request = createRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/vnd.api+json");

    QNetworkReply *reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
    });
}

void OfdbProvider::onReplyFinished(QNetworkReply *reply) {
    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[OfdbProvider] Netzwerkfehler:" << reply->errorString();
        emit errorOccurred(reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "[OfdbProvider] Ungültiges JSON erhalten.";
        emit errorOccurred("Ungültige Antwort von OFDb.");
        reply->deleteLater();
        return;
    }

    QJsonObject rootObj = doc.object();
    QJsonArray dataArray = rootObj["data"].toArray();

    // Wenn keine Treffer in der aktuellen Stufe erzielt wurden, automatisch nächste Stufe versuchen
    if (dataArray.isEmpty()) {
        qWarning() << "[OfdbProvider] Keine Treffer in Kaskadenstufe" << m_cascadeStep << ". Versuche nächste Stufe...";
        m_cascadeStep++;
        reply->deleteLater();
        executeCurrentStep();
        return;
    }

    // Den ersten/besten Treffer extrahieren
    QJsonObject obj = dataArray.first().toObject();
    QJsonObject attributes = obj["attributes"].toObject();

    MediaMetadata res;
    res.providerName = providerName();
    res.title = attributes["title"].toString();

    if (attributes.contains("field_year")) {
        res.releaseDate = QString::number(attributes["field_year"].toInt());
    }

    qDebug() << "[OfdbProvider] Treffer gefunden:" << res.title;
    emit resultReady(res);
    reply->deleteLater();
}

// Automatische Registrierung für die Factory
REGISTER_METADATA_PROVIDER(OfdbProvider)