#include "FernsehserienProvider.h"
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QDebug>

FernsehserienProvider::FernsehserienProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this)) {
}

void FernsehserienProvider::search(const QString &query, bool isSeries) {
    m_isCurrentSeries = isSeries;
    const quint64 generation = searchGeneration();
    m_currentState = StateSearch;
    m_currentSearchQuery = query;
    QUrl url("https://www.fernsehserien.de/suche/" + QUrl::toPercentEncoding(query));

    qDebug() << "\n[FernsehserienProvider] === STARTE SUCHE ===";
    qDebug() << "[FernsehserienProvider] Suchbegriff :" << query;
    qDebug() << "[FernsehserienProvider] Ziel-URL    :" << url.toString();

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");

    QNetworkReply *reply = m_manager->get(request);
    trackReply(reply, generation);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
    });
}

void FernsehserienProvider::resetSearchState() {
    m_currentState = StateSearch;
    m_cachedMeta = MediaMetadata();
    m_currentSearchQuery.clear();
}

void FernsehserienProvider::onReplyFinished(QNetworkReply *reply) {
    if (!isReplyCurrent(reply)) {
        if (reply) reply->deleteLater();
        return;
    }
    const quint64 generation = generationForReply(reply);

    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[FernsehserienProvider] NETZWERKFEHLER:" << reply->errorString();
        publishError(reply->errorString(), generation);
        reply->deleteLater();
        return;
    }

    QString htmlContent = QString::fromUtf8(reply->readAll());
    QUrl currentUrl = reply->url();
    reply->deleteLater();

    qDebug() << "[FernsehserienProvider] Antwort empfangen von URL:" << currentUrl.toString();
    qDebug() << "[FernsehserienProvider] HTML-Größe in Bytes:" << htmlContent.size();

    if (m_currentState == StateSearch) {
        qDebug() << "[FernsehserienProvider] Analysiere Suchergebnisseite...";

        QString detailUrlStr = "";

        // Datenbank-Regel: Suchergebnisse liegen im <ul class="suchergebnisse"> Block
        QRegularExpression resultsBlockRegex("<ul class=\"suchergebnisse\"[^>]*>(.*?)<\\/ul>", QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatch blockMatch = resultsBlockRegex.match(htmlContent);

        QString searchScope = htmlContent;
        if (blockMatch.hasMatch()) {
            searchScope = blockMatch.captured(1);
            qDebug() << "[FernsehserienProvider] -> Suchergebnisse-Block erfolgreich gefunden.";
        }

        // Ersten echten Treffer aus der Sendungsliste extrahieren
        QRegularExpression linkRegex("<li class=\"ep-hover suchergebnisse-sendung\"[^>]*>.*?href=\"([^\"]+)\"", QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatchIterator it = linkRegex.globalMatch(searchScope);

        if (it.hasNext()) {
            QRegularExpressionMatch m = it.next();
            detailUrlStr = m.captured(1);
            qDebug() << "[FernsehserienProvider] -> Erster Treffer extrahiert:" << detailUrlStr;
        } else {
            // Fallback
            QRegularExpression fallbackRegex("href=\"(https://www.fernsehserien.de/([^\"/]+))\"");
            QRegularExpressionMatchIterator fallbackIt = fallbackRegex.globalMatch(searchScope);
            while (fallbackIt.hasNext()) {
                QRegularExpressionMatch m = fallbackIt.next();
                QString slug = m.captured(2);
                if (slug != "serien-starts" && slug != "suche" && slug != "news" && slug != "streaming") {
                    detailUrlStr = m.captured(1);
                    qDebug() << "[FernsehserienProvider] -> Fallback-Treffer gewählt:" << detailUrlStr;
                    break;
                }
            }
        }

        if (!detailUrlStr.isEmpty()) {
            if (detailUrlStr.startsWith("/")) {
                detailUrlStr = "https://www.fernsehserien.de" + detailUrlStr;
            }

            qDebug() << "[FernsehserienProvider] Lade Detailseite:" << detailUrlStr;
            m_currentState = StateDetail;

            QNetworkRequest request;
            request.setUrl(QUrl(detailUrlStr));
            request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");

            QNetworkReply *detailReply = m_manager->get(request);
            trackReply(detailReply, generation);
            connect(detailReply, &QNetworkReply::finished, this, [this, detailReply]() {
                onReplyFinished(detailReply);
            });
            return;
        } else {
            qWarning() << "[FernsehserienProvider] KEINEN gültigen Serien-Link extrahiert! Kaskadenstufe erhöhen...";
            m_cascadeStep++;
            executeNextCascadeStep();
            return;
        }
    }
    else if (m_currentState == StateDetail) {
        qDebug() << "[FernsehserienProvider] Starte Parsing der Seriendetailseite...";
        m_cachedMeta = MediaMetadata();
        m_cachedMeta.providerName = providerName();

        QRegularExpression titleRegex("<h1[^>]*class=\"serien-titel\"[^>]*>(.*?)<\\/h1>");
        QRegularExpressionMatch titleMatch = titleRegex.match(htmlContent);
        if (titleMatch.hasMatch()) {
            m_cachedMeta.title = titleMatch.captured(1).remove(QRegularExpression("<[^>]*>")).trimmed();
            qDebug() << "[FernsehserienProvider] Titel gefunden:" << m_cachedMeta.title;
        }

        QRegularExpression genreRegex("itemprop=\"genre\" content=\"([^\"]+)\"");
        QRegularExpressionMatch genreMatch = genreRegex.match(htmlContent);
        if (genreMatch.hasMatch()) {
            m_cachedMeta.genre = genreMatch.captured(1).trimmed();
            qDebug() << "[FernsehserienProvider] Genre gefunden:" << m_cachedMeta.genre;
        }

        QRegularExpression yearRegex("<div class=\"serie-produktionsjahre\">.*?(\\d{4}–?\\d{0,4})");
        QRegularExpressionMatch yearMatch = yearRegex.match(htmlContent);
        if (yearMatch.hasMatch()) {
            m_cachedMeta.releaseDate = yearMatch.captured(1).trimmed();
            qDebug() << "[FernsehserienProvider] Jahr gefunden:" << m_cachedMeta.releaseDate;
        }

        QRegularExpression descRegex("<div itemprop=\"description\"[^>]*class=\"serie-beschreibung\"[^>]*>(.*?)<\\/div>");
        QRegularExpressionMatch descMatch = descRegex.match(htmlContent);
        if (descMatch.hasMatch()) {
            QString desc = descMatch.captured(1);
            desc.remove(QRegularExpression("<[^>]*>"));
            m_cachedMeta.synopsis = desc.simplified();
            qDebug() << "[FernsehserienProvider] Beschreibung gefunden (Länge):" << m_cachedMeta.synopsis.length();
        }

        // Datenbank-Regel: Button für den Episodenguide über data-event-category="button-episodenliste" ansteuern[cite: 2]
        QRegularExpression epButtonRegex("href=\"([^\"]+)\"[^>]*data-event-category=\"button-episodenliste\"", QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatch epMatch = epButtonRegex.match(htmlContent);

        if (!epMatch.hasMatch()) {
            epButtonRegex.setPattern("href=\"([^\"]+)\"[^>]*>\\s*<button[^>]*>Übersicht mit allen Folgen");
            epMatch = epButtonRegex.match(htmlContent);
        }

        if (epMatch.hasMatch()) {
            m_cachedMeta.isSeries = true;
            QString episodesUrl = epMatch.captured(1);

            if (episodesUrl.startsWith("/")) {
                episodesUrl = "https://www.fernsehserien.de" + episodesUrl;
            }

            qDebug() << "[FernsehserienProvider] Episodenguide-Link gefunden. Lade:" << episodesUrl;
            m_currentState = StateEpisodesGuide;

            QNetworkRequest request;
            request.setUrl(QUrl(episodesUrl));
            request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");

            QNetworkReply *epReply = m_manager->get(request);
            trackReply(epReply, generation);
            connect(epReply, &QNetworkReply::finished, this, [this, epReply]() {
                onReplyFinished(epReply);
            });
            return;
        } else {
            m_cachedMeta.isSeries = false;
            qDebug() << "[FernsehserienProvider] Kein Episodenguide -> Behandle als Film/Einzelsendung.";
            publishResult(m_cachedMeta, generation);
            return;
        }
    }
    else if (m_currentState == StateEpisodesGuide) {
        qDebug() << "[FernsehserienProvider] Starte strukturiertes Parsing der Staffeln/Sektionen...";
        MediaMetadata res = m_cachedMeta;

        // Datenbank-Regel: Jede Staffel/Auswertung ist ein Schema.org <section itemprop="containsSeason"> Block[cite: 2, 3]
        QRegularExpression seasonRegex("<section[^>]*itemprop=\"containsSeason\"[^>]*>(.*?)</section>", QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatchIterator seasonIt = seasonRegex.globalMatch(htmlContent);

        int validSeasonCounter = 1;

        while (seasonIt.hasNext()) {
            QRegularExpressionMatch seasonMatch = seasonIt.next();
            QString seasonHtml = seasonMatch.captured(1);

            // Kennung der Sektion (z.B. id="Deutsche-Ausstrahlung", id="Staffel-1", id="Originale-Ausstrahlung-Japan" etc.) ermitteln[cite: 2, 3]
            QRegularExpression headerIdRegex("id=\"([^\"]+)\"");
            QRegularExpressionMatch headerMatch = headerIdRegex.match(seasonHtml);
            QString sectionId = headerMatch.hasMatch() ? headerMatch.captured(1) : "";

            qDebug() << "[FernsehserienProvider] Prüfe Sektion-ID:" << sectionId;

            // Unerwünschte Fremd- oder Spezialausstrahlungen (wie Japan-Originale bei Anime oder DVD-Sektionen) überspringen
            if (sectionId.contains("Originale-Ausstrahlung", Qt::CaseInsensitive) ||
                sectionId.contains("Special", Qt::CaseInsensitive) ||
                sectionId.contains("DVD", Qt::CaseInsensitive)) {
                qDebug() << "[FernsehserienProvider] -> Sektion übersprungen (Fremd-Ausstrahlung/Special/DVD):" << sectionId;
                continue;
            }

            // Episodenzeilen innerhalb der gültigen Sektion auslesen (Schema.org TVEpisode / role="row")[cite: 2, 3]
            QRegularExpression epRowRegex("<a role=\"row\"[^>]*href=\"([^\"]+)\"[^>]*>(.*?)<\\/a>", QRegularExpression::DotMatchesEverythingOption);
            QRegularExpressionMatchIterator epIt = epRowRegex.globalMatch(seasonHtml);

            int epCounter = 1;
            int episodesInSeason = 0;

            while (epIt.hasNext()) {
                QRegularExpressionMatch epMatch = epIt.next();
                QString epRowHtml = epMatch.captured(2);

                EpisodeMetadata epMeta;
                epMeta.seasonNumber = validSeasonCounter;
                epMeta.episodeNumber = epCounter++;

                // Episodentitel auslesen[cite: 2, 3]
                QRegularExpression nameRegex("<span itemprop=\"name\">([^<]+)<\\/span>");
                QRegularExpressionMatch nameMatch = nameRegex.match(epRowHtml);
                if (nameMatch.hasMatch()) {
                    epMeta.title = nameMatch.captured(1).trimmed();
                } else {
                    epMeta.title = "Episode " + QString::number(epMeta.episodeNumber);
                }

                res.episodes.append(epMeta);
                episodesInSeason++;
            }

            if (episodesInSeason > 0) {
                qDebug() << "[FernsehserienProvider] -> Staffel" << validSeasonCounter << "(" << sectionId << ") übernommen mit" << episodesInSeason << "Episoden.";
                validSeasonCounter++;
            }
        }

        qDebug() << "[FernsehserienProvider] Episoden-Parsing abgeschlossen. Gesamtanzahl:" << res.episodes.size();

        // Log-Ausgabe zur Kontrolle der finalen Episodenstruktur
        qDebug() << "[FernsehserienProvider] --- Gespeicherte Episoden in MediaMetadata ---";
        for (const auto &ep : res.episodes) {
            qDebug().nospace() << "  Staffel " << ep.seasonNumber
                               << ", Episode " << ep.episodeNumber
                               << ": \"" << ep.title << "\"";
        }
        qDebug() << "[FernsehserienProvider] ----------------------------------------------";

        publishResult(res, generation);
        return;
    }

    publishResult(m_cachedMeta, generation);
}

REGISTER_METADATA_PROVIDER(FernsehserienProvider)