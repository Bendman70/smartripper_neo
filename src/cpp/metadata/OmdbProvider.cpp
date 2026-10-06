#include "OmdbProvider.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

#include "SettingsManager.h"

OmdbProvider::OmdbProvider(QObject *parent)
    : BaseMetadataProvider(parent), m_manager(new QNetworkAccessManager(this)) {}

void OmdbProvider::searchWithMaster(const MediaMetadata &masterMeta) {
    m_masterMeta = masterMeta;
    m_cascadeStep = 0;
    executeCurrentStep();
}

void OmdbProvider::executeCurrentStep() {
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
        qWarning() << "[OmdbProvider] Alle Kaskadenstufen für" << m_masterMeta.title << "erfolglos.";
        emit errorOccurred("OMDb: Keine Treffer nach allen Kaskadenstufen.");
        return;
    }

    qDebug() << "[OmdbProvider] Starte autonome Kaskadenstufe" << m_cascadeStep << "mit Query:" << query;
    search(query, m_masterMeta.isSeries);
}

void OmdbProvider::search(const QString &query, bool isSeries) {
    QString apiKey = SettingsManager::instance()->getSetting("src", "omdb_api_key").toString();

    if (apiKey.isEmpty()) {
        qWarning() << "[OmdbProvider] Kein OMDb API-Key in den Settings gefunden!";
        emit errorOccurred("OMDb API-Key fehlt in den Einstellungen.");
        return;
    }

    QUrl url("http://www.omdbapi.com/");
    QUrlQuery q;
    q.addQueryItem("apikey", apiKey);
    q.addQueryItem("t", query);
    q.addQueryItem("plot", "full");
    q.addQueryItem("r", "json");

    if (isSeries) {
        q.addQueryItem("type", "series");
    } else {
        q.addQueryItem("type", "movie");
    }

    url.setQuery(q);

    QNetworkRequest request = createRequest(url);
    QNetworkReply *reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
    });
}

void OmdbProvider::onReplyFinished(QNetworkReply *reply) {
    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject obj = doc.object();

    // Wenn OMDb keinen Treffer meldet, versuchen wir automatisch die nächste Kaskadenstufe
    if (obj["Response"].toString() == "False") {
        qDebug() << "[OmdbProvider] Keine Treffer in Kaskadenstufe" << m_cascadeStep << ". Versuche nächste Stufe...";
        m_cascadeStep++;
        reply->deleteLater();
        executeCurrentStep();
        return;
    }

    MediaMetadata meta;
    meta.providerName = providerName();
    meta.title = obj["Title"].toString();
    meta.releaseDate = obj["Year"].toString();
    meta.synopsis = obj["Plot"].toString();
    meta.coverArtUrl = obj["Poster"].toString();
    meta.isSeries = (obj["Type"].toString() == "series");

    emit resultReady(meta);
    reply->deleteLater();
}

REGISTER_METADATA_PROVIDER(OmdbProvider)