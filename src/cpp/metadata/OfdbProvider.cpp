#include "OfdbProvider.h"
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QDebug>

OfdbProvider::OfdbProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this)) {
}

void OfdbProvider::search(const QString &query, bool isSeries) {
    QUrl url("https://www.ofdb.de/suchergebnis/");

    qDebug() << "\n[OfdbProvider] === STARTE POST-SUCHE ===";
    qDebug() << "[OfdbProvider] Suchbegriff :" << query;

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    QUrlQuery postData;
    postData.addQueryItem("QSinput", query);

    QNetworkReply *reply = m_manager->post(request, postData.query(QUrl::FullyEncoded).toUtf8());

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onReplyFinished(reply);
    });
}

void OfdbProvider::onReplyFinished(QNetworkReply *reply) {
    QVariant redirectAttr = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
    if (redirectAttr.isValid()) {
        QUrl redirectUrl = redirectAttr.toUrl();
        if (redirectUrl.isRelative()) {
            redirectUrl = reply->url().resolved(redirectUrl);
        }
        qDebug() << "[OfdbProvider] Folge HTTP-Redirect zu:" << redirectUrl.toString();
        reply->deleteLater();

        QNetworkRequest request(redirectUrl);
        request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");
        QNetworkReply *newReply = m_manager->get(request);
        connect(newReply, &QNetworkReply::finished, this, [this, newReply]() {
            onReplyFinished(newReply);
        });
        return;
    }

    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[OfdbProvider] NETZWERKFEHLER:" << reply->errorString();
        emit errorOccurred(reply->errorString());
        reply->deleteLater();
        return;
    }

    QString htmlContent = QString::fromUtf8(reply->readAll());
    QUrl currentUrl = reply->url();
    reply->deleteLater();

    qDebug() << "[OfdbProvider] Antwort empfangen von URL:" << currentUrl.toString();

    // 1. SCHRITT: Suchergebnisseite abfangen
    bool isDetailView = htmlContent.contains("itemtype=\"https://schema.org/Movie\"") || htmlContent.contains("HeaderFilmTitel") || htmlContent.contains("Inhaltsangabe");

    if (!isDetailView) {
        qDebug() << "[OfdbProvider] -> Suchergebnisseite erkannt. Isoliere 'TabelleBody'...";

        QRegularExpression tableBodyRegex("<tbody[^>]*id=\"TabelleBody\"[^>]*>(.*?)<\\/tbody>", QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatch tableMatch = tableBodyRegex.match(htmlContent);

        QString searchScope = htmlContent;
        if (tableMatch.hasMatch()) {
            searchScope = tableMatch.captured(1);
        }

        QRegularExpression linkRegex("href=\"(?:https?://(?:www\\.)?ofdb\\.de)?/?(film/\\d+,[^\"]+)\"");
        QRegularExpressionMatch match = linkRegex.match(searchScope);

        if (match.hasMatch()) {
            QString filmPath = match.captured(1);
            QUrl detailUrl("https://www.ofdb.de/" + filmPath);
            qDebug() << "[OfdbProvider] Oberster Treffer entdeckt! Lade Detailseite:" << detailUrl.toString();

            QNetworkRequest request(detailUrl);
            request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");
            QNetworkReply *detailReply = m_manager->get(request);
            connect(detailReply, &QNetworkReply::finished, this, [this, detailReply]() {
                onReplyFinished(detailReply);
            });
            return;
        } else {
            qWarning() << "[OfdbProvider] KEINEN Film-Link gefunden. Versuche nächste Kaskadenstufe...";
            m_cascadeStep++;
            executeNextCascadeStep();
            return;
        }
    }

    bool isPlotPage = htmlContent.contains("Inhaltsangabe") && htmlContent.contains("bodytext");
    static MediaMetadata cachedMeta;

    if (!isPlotPage) {
        // --- 2. SCHRITT: HAUPT-DETAILSEITE PARSEN & BASISDATEN SICHERN ---
        cachedMeta = MediaMetadata();
        cachedMeta.providerName = providerName();

        // Haupttitel & Jahr auslesen
        QRegularExpression titleRegex("<h1[^>]*itemprop=\"name\"[^>]*>(.*?)<\\/h1>");
        QRegularExpressionMatch titleMatch = titleRegex.match(htmlContent);
        if (titleMatch.hasMatch()) {
            QString rawTitleYear = titleMatch.captured(1).trimmed();
            QRegularExpression yearRegex("(.*)\\s+\\((\\d{4})\\)$");
            QRegularExpressionMatch yearMatch = yearRegex.match(rawTitleYear);
            if (yearMatch.hasMatch()) {
                cachedMeta.title = yearMatch.captured(1).trimmed();
                cachedMeta.releaseDate = yearMatch.captured(2).trimmed();
            } else {
                cachedMeta.title = rawTitleYear;
            }
        }

        // Originaltitel auslesen
        QRegularExpression origRegex("<b>Originaltitel:<\\/b><\\/dt>\\s*<dd>(.*?)<\\/dd>");
        QRegularExpressionMatch origMatch = origRegex.match(htmlContent);
        if (origMatch.hasMatch()) {
            cachedMeta.originalTitle = origMatch.captured(1).trimmed();
        }

        // Herstellungsland auslesen
        QRegularExpression countryRegex("itemprop=\"countryOfOrigin\">([^<]+)<\\/span>");
        QRegularExpressionMatch countryMatch = countryRegex.match(htmlContent);
        if (countryMatch.hasMatch()) {
            cachedMeta.country = countryMatch.captured(1).trimmed();
        }

        // Genres auslesen
        QStringList rawGenres;
        QRegularExpression genreRegex("itemprop=\"genre\">([^<]+)<\\/span>");
        QRegularExpressionMatchIterator genreIt = genreRegex.globalMatch(htmlContent);
        while (genreIt.hasNext()) {
            QRegularExpressionMatch match = genreIt.next();
            QString genre = match.captured(1).trimmed();
            if (!genre.isEmpty() && !rawGenres.contains(genre)) {
                rawGenres.append(genre);
            }
        }
        if (!rawGenres.isEmpty()) {
            cachedMeta.genre = rawGenres.join(", ");
        }

        // Weiterlesen-Link zur Plot-Seite suchen
        QRegularExpression plotLinkRegex("href=\"(https://www.ofdb.de/film/\\d+,\\d+,[^/]+/plot/)\"");
        QRegularExpressionMatch plotMatch = plotLinkRegex.match(htmlContent);
        if (plotMatch.hasMatch()) {
            QString plotUrl = plotMatch.captured(1);
            qDebug() << "[OfdbProvider] Basisdaten gesichert. Wechsle zur Plot-Seite:" << plotUrl;

            QNetworkRequest request(plotUrl);
            request.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");
            QNetworkReply *plotReply = m_manager->get(request);
            connect(plotReply, &QNetworkReply::finished, this, [this, plotReply]() {
                onReplyFinished(plotReply);
            });
            return;
        }
    }

    // --- 3. SCHRITT: PLOT-SEITE PARSEN (Vollständiger Text & Cover von hier greifen) ---
    MediaMetadata res = cachedMeta;

    // Vollständige Beschreibung einlesen
    QRegularExpression h4Regex("<h4[^>]*class=\"mb15\"[^>]*>(.*?)<\\/h4>", QRegularExpression::DotMatchesEverythingOption);
    QRegularExpressionMatch h4Match = h4Regex.match(htmlContent);

    if (h4Match.hasMatch()) {
        QString part1 = h4Match.captured(1).trimmed();
        QRegularExpression pRegex("<div class=\"col-sm-9 bodytext\">.*?<p>(.*?)<\\/p>", QRegularExpression::DotMatchesEverythingOption);
        QRegularExpressionMatch pMatch = pRegex.match(htmlContent);
        if (pMatch.hasMatch()) {
            QString part2 = pMatch.captured(1).trimmed();
            part1.remove(QRegularExpression("<[^>]*>"));
            part2.remove(QRegularExpression("<[^>]*>"));
            part1.remove(QRegularExpression("\\s*\\.\\.\\.\\s*$"));
            part2.remove(QRegularExpression("^\\s*\\.\\.\\.\\s*"));
            res.synopsis = (part1 + " " + part2).simplified();
            res.synopsis.replace("&quot;", "\"");
            res.synopsis.replace("&amp;", "&");
        }
    }

    // Cover direkt von der Plot-Seite auslesen (z.B. <img src="..." class="cover-shadow ...">)
    // Cover direkt von der Plot-Seite oder Detailseite auslesen
    QString coverUrlStr;
    QRegularExpression coverRegex("<img[^>]*src=\"([^\"]+)\"[^>]*class=\"[^\"]*cover-shadow[^\"]*\"");
    QRegularExpressionMatch coverMatch = coverRegex.match(htmlContent);

    if (coverMatch.hasMatch()) {
        QString coverPath = coverMatch.captured(1).trimmed();
        if (coverPath.startsWith("./")) coverPath.remove(0, 1);
        if (coverPath.startsWith("/")) coverUrlStr = "https://www.ofdb.de" + coverPath;
        else if (!coverPath.startsWith("http")) coverUrlStr = "https://www.ofdb.de/" + coverPath;
        else coverUrlStr = coverPath;
    } else {
        // Fallback OpenGraph Image
        QRegularExpression ogCoverRegex("<meta property=\"og:image\" content=\"([^\"]+)\"");
        QRegularExpressionMatch ogMatch = ogCoverRegex.match(htmlContent);
        if (ogMatch.hasMatch()) {
            coverUrlStr = ogMatch.captured(1).trimmed();
        }
    }
    // --- 4. SCHRITT: Cover-Bild binär herunterladen ---
    if (!coverUrlStr.isEmpty()) {
        qDebug() << "[OfdbProvider] Lade Cover-Bild binär von der Plot-Seite:" << coverUrlStr;
        QNetworkRequest imgRequest(coverUrlStr);
        imgRequest.setHeader(QNetworkRequest::UserAgentHeader, "Mozilla/5.0 (X11; Linux x86_64; rv:120.0) Gecko/20100101 Firefox/120.0");

        QNetworkReply *imgReply = m_manager->get(imgRequest);
        connect(imgReply, &QNetworkReply::finished, this, [this, imgReply, res]() mutable {
            // WICHTIG: Erst prüfen, ob kein Fehler vorliegt und der Socket/Device überhaupt geöffnet ist!
            if (imgReply->error() == QNetworkReply::NoError && imgReply->isOpen()) {
                res.coverData = imgReply->readAll();
                qDebug() << "[OfdbProvider] Cover erfolgreich heruntergeladen. Größe in Bytes:" << res.coverData.size();
            } else {
                qWarning() << "[OfdbProvider] Fehler beim Download des Covers:" << imgReply->errorString();
            }
            imgReply->deleteLater();

            qDebug() << "[OfdbProvider] PARSING & COVER VOLLSTÄNDIG ABGESCHLOSSEN.";
            emit resultReady(res);
        });
        return;
    }

    qDebug() << "[OfdbProvider] PARSING ABGESCHLOSSEN (Ohne Cover):";
    emit resultReady(res);
}

REGISTER_METADATA_PROVIDER(OfdbProvider)