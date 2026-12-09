#include "AiMetadataProvider.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QRegularExpression>
#include <QTimer>

#include "SettingsManager.h"
#include "DvdAnalyzer.h"

AiMetadataProvider::AiMetadataProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this)) {
}

void AiMetadataProvider::search(const QString &rawQuery, bool isSeries) {
    const quint64 generation = searchGeneration();
    m_isSeriesMode = isSeries;
    m_currentRawQuery = rawQuery;
    m_retryCount = 0;
    qDebug() << "[AiMetadataProvider] Starte Analyse für Rohwert:" << rawQuery;

    QString apiKey = SettingsManager::instance()->getSetting("src", "ai_api_key").toString().trimmed();
    QString baseUrl = SettingsManager::instance()->getSetting("src", "ai_api_url").toString().trimmed();

    if (baseUrl.isEmpty() || apiKey.isEmpty()) {
        qDebug() << "[AiMetadataProvider] AI-API-URL oder API-Key nicht hinterlegt. Nutze lokalen Fallback.";
        processLocalHeuristic(rawQuery, generation);
        return;
    }

    QString apiUrl = baseUrl;
    if (apiUrl.isEmpty() || !apiUrl.contains("interactions")) {
        apiUrl = "https://generativelanguage.googleapis.com/v1beta/interactions";
    }

    QUrl url(apiUrl);

    // JSON-Payload im interactions-Format mit gemini-3.8-flash
    QJsonObject jsonBody;
    jsonBody["model"] = "gemini-3.8-flash";

    // Vorab-Bereinigung über den DvdAnalyzer nutzen (entfernt Unterstriche, Disc-Zusätze etc.)
    QString preCleaned = DvdAnalyzer::cleanMediaTitle(rawQuery);
    if (preCleaned.isEmpty()) {
        preCleaned = rawQuery;
    }

    // Präziser Kontext: Hinweis, dass es sich um einen Teilstring / Fragment für physische Medien handelt
    QString mediaTypeHint = m_isSeriesMode
                                ? "Es handelt sich hierbei um einen Teilstring/Schnipsel einer Fernsehserie, Dokumentationsreihe oder DVD-Box, die physisch auf DVD erschienen ist."
                                : "Es handelt sich hierbei um einen Teilstring/Schnipsel eines Spielfilms, der physisch auf DVD (oder Blu-ray) erschienen ist.";

    QString promptText = QString(
                             "Du bist ein Experte für Film- und Serien-Metadaten und physische Medien (DVD/Blu-ray).\n"
                             "%3\n"
                             "Der originale rohe Ordner-/Dateiname war: \"%1\"\n"
                             "Bereinigter Teilstring/Suchschnipsel: \"%2\"\n\n"
                             "Aufgaben:\n"
                             "1. Nutze den Teilschnipsel als Hinweis, um den echten, vollständigen offiziellen deutschen Titel der offiziellen DVD-Veröffentlichung zu finden.\n"
                             "2. Da es sich nur um ein Fragment/Teilstring handelt, vervollständige es logisch zum korrekten Gesamt-Serien- oder Film-Titel.\n"
                             "3. Füge keine führenden Artikel wie 'Der', 'Die' oder 'Das' hinzu, wenn sie im Original-/Teilschnipsel nicht enthalten waren. Behalte die exakte Schreibweise bei.\n"
                             "4. Ignoriere rein digitale Streams oder Eigenproduktionen ohne DVD-Release.\n"
                             "5. Ermittle das Erstellungs-/Erscheinungsjahr der physischen Veröffentlichung, falls bekannt.\n\n"
                             "Antworte AUSSCHLIESSLICH im folgenden JSON-Format ohne weiteren Text:\n"
                             "{\n"
                             "  \"title\": \"Vollständiger Name\",\n"
                             "  \"year\": \"YYYY\"\n"
                             "}"
                             ).arg(rawQuery).arg(preCleaned).arg(mediaTypeHint);

    jsonBody["input"] = promptText;

    executePostRequest(url, QJsonDocument(jsonBody).toJson(), generation);
}

void AiMetadataProvider::resetSearchState() {
    m_currentRawQuery.clear();
    m_retryCount = 0;
}

void AiMetadataProvider::executePostRequest(const QUrl &url, const QByteArray &jsonData, quint64 generation) {
    if (!isCurrentSearch(generation)) {
        return;
    }
    QString apiKey = SettingsManager::instance()->getSetting("src", "ai_api_key").toString().trimmed();

    QNetworkRequest request = createRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    // Timeout auf 60 Sekunden erhöht, um der KI genügend Verarbeitungszeit zu geben
    request.setTransferTimeout(60000);

    request.setRawHeader("x-goog-api-key", apiKey.toUtf8());
    request.setRawHeader("Api-Revision", "2026-05-20");

    QNetworkReply *reply = m_manager->post(request, jsonData);
    trackReply(reply, generation);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onAiResponseFinished(reply);
    });
}

void AiMetadataProvider::processLocalHeuristic(const QString &rawQuery, quint64 generation) {
    if (!isCurrentSearch(generation)) {
        return;
    }
    QString cleanedTitle = DvdAnalyzer::cleanMediaTitle(rawQuery);

    MediaMetadata masterMeta;
    masterMeta.providerName = "Fallback-Master";
    masterMeta.title = cleanedTitle.isEmpty() ? rawQuery : cleanedTitle;
    masterMeta.isSeries = m_isSeriesMode;

    publishResult(masterMeta, generation);
}

void AiMetadataProvider::onAiResponseFinished(QNetworkReply *reply) {
    if (!isReplyCurrent(reply)) {
        if (reply) reply->deleteLater();
        return;
    }
    const quint64 generation = generationForReply(reply);

    // HTTP-Statuscode prüfen (wichtig für 503 / 429 Erfassung)
    int httpStatusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    if (reply->error() != QNetworkReply::NoError || httpStatusCode == 503 || httpStatusCode == 429) {
        QString errStr = reply->errorString();
        reply->deleteLater();

        // Wenn es ein Server-Überlastungsfehler (503) oder Rate-Limit (429) ist und wir noch Retries übrig haben:
        if ((httpStatusCode == 503 || httpStatusCode == 429) && m_retryCount < MAX_RETRIES) {
            m_retryCount++;
            int delayMs = m_retryCount * 1500; // 1.5 Sekunde, beim 2. Mal 3 Sekunden warten
            qWarning() << "[AiMetadataProvider] Server meldet Überlastung (Status" << httpStatusCode
                       << "). Starte Wiederholungsversuch" << m_retryCount << "von" << MAX_RETRIES
                       << "in" << delayMs << "ms...";

            // Payload für den Retry vorbereiten
            QString apiKey = SettingsManager::instance()->getSetting("src", "ai_api_key").toString().trimmed();
            QString baseUrl = SettingsManager::instance()->getSetting("src", "ai_api_url").toString().trimmed();
            if (baseUrl.isEmpty() || !baseUrl.contains("interactions")) baseUrl = "https://generativelanguage.googleapis.com/v1beta/interactions";
            QUrl url(baseUrl);

            QJsonObject jsonBody;
            jsonBody["model"] = "gemini-3.8-flash";

            QString mediaTypeHint = m_isSeriesMode
                                        ? "Es handelt sich hierbei um eine Fernsehserie, eine Dokumentationsreihe oder eine DVD-Box, die garantiert physisch auf DVD erschienen ist."
                                        : "Es handelt sich hierbei um einen Spielfilm, der garantiert physisch auf DVD (oder Blu-ray) erschienen ist.";

            QString promptText = QString(
                                     "Du bist ein Experte für Film- und Serien-Metadaten.\n"
                                     "%2\n"
                                     "Analysiere den folgenden rohen Dateinamen / Ordnernamen: \"%1\"\n\n"
                                     "Antworte AUSSCHLIESSLICH im folgenden JSON-Format:\n"
                                     "{\n  \"title\": \"Vollständiger Name\",\n  \"year\": \"YYYY\"\n}"
                                     ).arg(m_currentRawQuery).arg(mediaTypeHint);

            jsonBody["input"] = promptText;
            QByteArray payload = QJsonDocument(jsonBody).toJson();

            QTimer::singleShot(delayMs, this, [this, url, payload, generation]() {
                executePostRequest(url, payload, generation);
            });
            return;
        }

        qWarning() << "[AiMetadataProvider] API-Fehler beim KI-Dienst:" << errStr << "(Status:" << httpStatusCode << "). Fange mit lokalem Fallback ab.";
        processLocalHeuristic(m_currentRawQuery, generation);
        return;
    }

    QByteArray data = reply->readAll();
    reply->deleteLater();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject rootObj = doc.object();

    QString extractedTitle = "";
    QString extractedYear = "";

    if (rootObj.contains("steps")) {
        QJsonArray steps = rootObj["steps"].toArray();
        for (int i = 0; i < steps.size(); ++i) {
            QJsonObject step = steps[i].toObject();
            if (step.contains("content")) {
                QJsonArray contentArray = step["content"].toArray();
                for (int j = 0; j < contentArray.size(); ++j) {
                    QJsonObject contentObj = contentArray[j].toObject();
                    if (contentObj["type"].toString() == "text" && contentObj.contains("text")) {
                        QString aiText = contentObj["text"].toString().trimmed();

                        aiText.remove(QRegularExpression(R"(^```json\s*)"));
                        aiText.remove(QRegularExpression(R"(^```\s*)"));
                        aiText.remove(QRegularExpression(R"(\s*```$)"));

                        QJsonDocument innerDoc = QJsonDocument::fromJson(aiText.toUtf8());
                        if (!innerDoc.isNull() && innerDoc.isObject()) {
                            QJsonObject metaObj = innerDoc.object();
                            extractedTitle = metaObj["title"].toString();
                            extractedYear = metaObj["year"].toString();
                        } else {
                            extractedTitle = aiText;
                        }
                        break;
                    }
                }
            }
            if (!extractedTitle.isEmpty()) break;
        }
    }

    if (extractedTitle.isEmpty()) {
        qWarning() << "[AiMetadataProvider] Konnte Titel nicht aus KI-Antwort extrahieren. Nutze lokalen Fallback.";
        processLocalHeuristic(m_currentRawQuery, generation);
        return;
    }

    MediaMetadata masterMeta;
    masterMeta.providerName = providerName();
    masterMeta.title = extractedTitle;
    masterMeta.releaseDate = extractedYear;
    masterMeta.isSeries = m_isSeriesMode;

    qDebug() << "[AiMetadataProvider] KI-Ergebnis erfolgreich extrahiert - Titel:" << extractedTitle << "Jahr:" << extractedYear;
    publishResult(masterMeta, generation);
}

// Automatische Registrierung für die Factory
REGISTER_METADATA_PROVIDER(AiMetadataProvider)