#include "TmdbProvider.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include "SettingsManager.h"

TmdbProvider::TmdbProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this)) {
}

void TmdbProvider::search(const QString &query, bool isSeries) {
    QString apiKey = SettingsManager::instance()->getSetting("src", "tmdb_api_key").toString().trimmed();

    // Endpoint je nach Serien- oder Film-Modus anpassen
    QString endpoint = m_isCurrentSeries
                           ? "https://api.themoviedb.org/3/search/tv"
                           : "https://api.themoviedb.org/3/search/movie";

    QUrl url(endpoint);
    QUrlQuery q;
    q.addQueryItem("query", query);
    q.addQueryItem("language", "de-DE");
    if (!apiKey.isEmpty()) {
        q.addQueryItem("api_key", apiKey);
    }
    url.setQuery(q);

    QNetworkRequest request = createRequest(url);
    QNetworkReply *reply = m_manager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
    });
}

void TmdbProvider::onReplyFinished(QNetworkReply *reply) {
    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[TmdbProvider] Netzwerkfehler:" << reply->errorString();
        emit errorOccurred(reply->errorString());
        reply->deleteLater();
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);

    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "[TmdbProvider] Ungültiges JSON erhalten.";
        emit errorOccurred("Ungültige Antwort von TMDb.");
        reply->deleteLater();
        return;
    }

    QJsonObject rootObj = doc.object();
    QJsonArray resultsArray = rootObj["results"].toArray();

    // Wenn keine Treffer in der aktuellen Stufe: Nächste Stufe der Basisklasse triggern!
    if (resultsArray.isEmpty()) {
        qWarning() << "[TmdbProvider] Keine Treffer in Kaskadenstufe" << m_cascadeStep << ". Versuche nächste Stufe...";
        m_cascadeStep++;
        reply->deleteLater();
        executeNextCascadeStep(); // Triggert automatisch den nächsten Query aus BaseMetadataProvider
        return;
    }

    // Den ersten/besten Treffer extrahieren
    QJsonObject obj = resultsArray.first().toObject();

    MediaMetadata res;
    res.providerName = providerName();
    res.isSeries = m_isCurrentSeries;

    // TMDb unterscheidet bei Filmen ("title") und Serien ("name")
    if (m_isCurrentSeries) {
        res.title = obj["name"].toString();
        res.releaseDate = obj["first_air_date"].toString(); // JJJJ-MM-TT
    } else {
        res.title = obj["title"].toString();
        res.releaseDate = obj["release_date"].toString();   // JJJJ-MM-TT
    }

    res.synopsis = obj["overview"].toString();

    // Poster-Pfad aufbereiten, falls vorhanden
    QString posterPath = obj["poster_path"].toString();
    if (!posterPath.isEmpty()) {
        res.coverArtUrl = "https://image.tmdb.org/t/p/w500" + posterPath;
    }

    qDebug() << "[TmdbProvider] Treffer gefunden:" << res.title << "(" << res.releaseDate.left(4) << ")";
    emit resultReady(res);
    reply->deleteLater();
}

// Automatische Registrierung für die Factory
REGISTER_METADATA_PROVIDER(TmdbProvider)