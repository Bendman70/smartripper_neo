#include "TmdbProvider.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>

#include "SettingsManager.h"

TmdbProvider::TmdbProvider(QObject *parent)
    : BaseMetadataProvider(parent), m_manager(new QNetworkAccessManager(this)) {}

QString TmdbProvider::getBearerToken() const {
    return SettingsManager::instance()->getSetting("src", "tmdb_api_token").toString();
}

void TmdbProvider::searchWithMaster(const MediaMetadata &masterMeta) {
    m_masterMeta = masterMeta;
    m_cascadeStep = 0;
    executeCurrentStep();
}

void TmdbProvider::search(const QString &query, bool isSeries) {
    m_isCurrentSearchSeries = isSeries;

    QString apiToken = getBearerToken();
    if (apiToken.isEmpty()) {
        qWarning() << "[TmdbProvider] Kein TMDb API-Token in den Settings gefunden!";
        emit errorOccurred("TMDb API-Token fehlt in den Einstellungen.");
        return;
    }

    QString endpoint = isSeries
                           ? "https://api.themoviedb.org/3/search/tv"
                           : "https://api.themoviedb.org/3/search/movie";

    QUrl url(endpoint);
    QUrlQuery q;
    q.addQueryItem("query", query);
    q.addQueryItem("language", "de-DE");
    url.setQuery(q);

    QNetworkRequest request = createRequest(url);
    request.setRawHeader("Authorization", QString("Bearer %1").arg(apiToken).toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_manager->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onSearchReplyFinished(reply);
    });
}

void TmdbProvider::executeCurrentStep() {
    QString query;

    switch (m_cascadeStep) {
    case 0:
        // Stufe 0: Präzise Suche mit Titel + Jahr (falls vorhanden)
        query = m_masterMeta.title;
        if (!m_masterMeta.releaseDate.isEmpty()) {
            query += " " + m_masterMeta.releaseDate.left(4);
        }
        break;

    case 1:
        // Stufe 1: Nur der reine Titel als Fallback
        query = m_masterMeta.title;
        break;

    default:
        qWarning() << "[TmdbProvider] Alle Kaskadenstufen für" << m_masterMeta.title << "erfolglos.";
        emit errorOccurred("TMDb: Keine Treffer nach allen Kaskadenstufen.");
        return;
    }

    qDebug() << "[TmdbProvider] Starte autonome Kaskadenstufe" << m_cascadeStep << "mit Query:" << query;
    search(query, m_masterMeta.isSeries);
}

void TmdbProvider::onSearchReplyFinished(QNetworkReply *reply) {
    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(reply->errorString());
        reply->deleteLater();
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    QJsonObject root = doc.object();
    QJsonArray results = root["results"].toArray();

    if (results.isEmpty()) {
        qDebug() << "[TmdbProvider] Keine Treffer in Stufe" << m_cascadeStep << ". Versuche nächste Stufe...";
        m_cascadeStep++;
        reply->deleteLater();
        executeCurrentStep();
        return;
    }

    QJsonObject bestMatch = results.first().toObject();
    int id = bestMatch["id"].toInt();

    if (m_isCurrentSearchSeries) {
        fetchTvDetails(id);
    } else {
        fetchMovieDetails(id);
    }

    reply->deleteLater();
}

void TmdbProvider::fetchMovieDetails(int movieId) {
    QString endpoint = QString("https://api.themoviedb.org/3/movie/%1").arg(movieId);
    QUrl url(endpoint);
    QUrlQuery q;
    q.addQueryItem("language", "de-DE");
    url.setQuery(q);

    QNetworkRequest request = createRequest(url);
    request.setRawHeader("Authorization", QString("Bearer %1").arg(getBearerToken()).toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonObject obj = doc.object();

            MediaMetadata meta;
            meta.providerName = providerName();
            meta.isSeries = false;
            meta.title = obj["title"].toString();
            meta.originalTitle = obj["original_title"].toString();
            meta.synopsis = obj["overview"].toString();
            meta.releaseDate = obj["release_date"].toString();
            meta.coverArtUrl = "https://image.tmdb.org/t/p/original" + obj["poster_path"].toString();

            emit resultReady(meta);
        } else {
            emit errorOccurred(reply->errorString());
        }
        reply->deleteLater();
    });
}

void TmdbProvider::fetchTvDetails(int tvId) {
    QString endpoint = QString("https://api.themoviedb.org/3/tv/%1").arg(tvId);
    QUrl url(endpoint);
    QUrlQuery q;
    q.addQueryItem("language", "de-DE");
    url.setQuery(q);

    QNetworkRequest request = createRequest(url);
    request.setRawHeader("Authorization", QString("Bearer %1").arg(getBearerToken()).toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply *reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            QJsonObject obj = doc.object();

            MediaMetadata meta;
            meta.providerName = providerName();
            meta.isSeries = true;
            meta.title = obj["name"].toString();
            meta.synopsis = obj["overview"].toString();
            meta.releaseDate = obj["first_air_date"].toString();
            meta.coverArtUrl = "https://image.tmdb.org/t/p/original" + obj["poster_path"].toString();

            emit resultReady(meta);
        } else {
            emit errorOccurred(reply->errorString());
        }
        reply->deleteLater();
    });
}

REGISTER_METADATA_PROVIDER(TmdbProvider)