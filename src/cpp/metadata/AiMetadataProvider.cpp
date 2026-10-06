#include "AiMetadataProvider.h"
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QRegularExpression>

#include "SettingsManager.h"

AiMetadataProvider::AiMetadataProvider(QObject *parent)
    : BaseMetadataProvider(parent),
    m_manager(new QNetworkAccessManager(this)) {
}

void AiMetadataProvider::search(const QString &rawQuery, bool isSeries) {
    m_isSeriesMode = isSeries;
    m_currentRawQuery = rawQuery;
    qDebug() << "[AiMetadataProvider] Starte Analyse für Rohwert:" << rawQuery;

    // Konfiguration aus den Settings laden
    //QString apiUrl = SettingsManager::instance()->getSetting("src", "ai_api_url").toString();
    QString apiKey = SettingsManager::instance()->getSetting("src", "ai_api_key").toString();
    QString apiUrl = SettingsManager::instance()->getSetting("src", "ai_api_url").toString() + apiKey;

    // Optionale Prüfung: Wenn URL oder Key fehlen, direkt den lokalen Fallback nutzen
    if (apiUrl.isEmpty() || apiKey.isEmpty()) {
        qDebug() << "[AiMetadataProvider] AI-API-URL oder API-Key nicht hinterlegt. Nutze intelligenten lokalen Fallback.";
        processLocalHeuristic(rawQuery);
        return;
    }

    // Request an den Gemini-Endpunkt vorbereiten
    QUrl url(apiUrl);
    QNetworkRequest request = createRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setTransferTimeout(15000);

    // WICHTIG: Google Gemini erwartet den API-Key im x-goog-api-key Header (nicht als Bearer Token)
    request.setRawHeader("x-goog-api-key", apiKey.toUtf8());

    // JSON-Payload im offiziellen Gemini API Format (generateContent)
    QJsonObject jsonBody;

    QJsonArray parts;
    QJsonObject partText;
    partText["text"] = QString(
                           "Du bist ein Experte für Film- und Serien-Metadaten.\n"
                           "Analysiere den folgenden rohen Dateinamen / Ordnernamen: \"%1\"\n\n"
                           "Aufgaben:\n"
                           "1. Identifiziere den echten, vollständigen offiziellen deutschen Film- oder Serientitel.\n"
                           "2. Vervollständige bekannte Abkürzungen und unvollständige Namen (korrigiere kryptische Kürzel oder abgekürzte Begriffe eigenständig auf den echten Titel).\n"
                           "3. Entferne alle technischen Zusätze wie 'DVD1', 'Disc 2', '1080p', Dateiendungen oder Release-Gruppen.\n"
                           "4. Ermittle das Erstellungs-/Erscheinungsjahr, falls bekannt.\n\n"
                           "Antworte AUSSCHLIESSLICH im folgenden JSON-Format ohne weiteren Text:\n"
                           "{\n"
                           "  \"title\": \"Vollständiger Name\",\n"
                           "  \"year\": \"YYYY\"\n"
                           "}"
                           ).arg(rawQuery);    parts.append(partText);

    QJsonObject contentObj;
    contentObj["parts"] = parts;

    QJsonArray contentsArray;
    contentsArray.append(contentObj);
    jsonBody["contents"] = contentsArray;

    QNetworkReply *reply = m_manager->post(request, QJsonDocument(jsonBody).toJson());

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        onAiResponseFinished(reply);
    });
}

void AiMetadataProvider::processLocalHeuristic(const QString &rawQuery) {
    QString cleanedTitle = rawQuery;
    QString detectedYear = "";

    // Robuste Regex-Heuristik für Jahreszahlen
    QRegularExpression yearRegex(R"(\b(19\d{2}|20\d{2})\b)");
    QRegularExpressionMatch yearMatch = yearRegex.match(rawQuery);
    if (yearMatch.hasMatch()) {
        detectedYear = yearMatch.captured(1);
        cleanedTitle.remove(detectedYear);
    }

    cleanedTitle.replace('.', ' ');
    cleanedTitle.replace('_', ' ');
    cleanedTitle = cleanedTitle.trimmed();

    MediaMetadata masterMeta;
    masterMeta.providerName = providerName();
    masterMeta.title = cleanedTitle.isEmpty() ? rawQuery : cleanedTitle;
    masterMeta.releaseDate = detectedYear;
    masterMeta.isSeries = m_isSeriesMode;

    emit resultReady(masterMeta);
}

void AiMetadataProvider::onAiResponseFinished(QNetworkReply *reply) {
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        qWarning() << "[AiMetadataProvider] API-Fehler beim KI-Dienst:" << reply->errorString() << ". Fange mit lokalem Fallback ab.";
        processLocalHeuristic(m_currentRawQuery);
        return;
    }

    QByteArray data = reply->readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonObject rootObj = doc.object();

    QString extractedTitle = "";
    QString extractedYear = "";

    // Gemini-Antwortstruktur durchgehen: candidates -> content -> parts -> text
    if (rootObj.contains("candidates")) {
        QJsonArray candidates = rootObj["candidates"].toArray();
        if (!candidates.isEmpty()) {
            QJsonObject candidate = candidates[0].toObject();
            QJsonObject content = candidate["content"].toObject();
            QJsonArray parts = content["parts"].toArray();
            if (!parts.isEmpty()) {
                QString aiText = parts[0].toObject()["text"].toString().trimmed();

                // Falls die KI Markdown-Codeblöcke verwendet (z.B. ```json ... ```), diese entfernen
                aiText.remove(QRegularExpression(R"(^```json\s*)"));
                aiText.remove(QRegularExpression(R"(^```\s*)"));
                aiText.remove(QRegularExpression(R"(\s*```$)"));

                // Versuchen, das von der KI gelieferte JSON zu parsen
                QJsonDocument innerDoc = QJsonDocument::fromJson(aiText.toUtf8());
                if (!innerDoc.isNull() && innerDoc.isObject()) {
                    QJsonObject metaObj = innerDoc.object();
                    extractedTitle = metaObj["title"].toString();
                    extractedYear = metaObj["year"].toString();
                } else {
                    // Fallback, falls die KI kein reines JSON geliefert hat, den Text als Titel nehmen
                    extractedTitle = aiText;
                }
            }
        }
    }

    // Wenn das Extrahieren fehlgeschlagen ist, Fallback nutzen
    if (extractedTitle.isEmpty()) {
        qWarning() << "[AiMetadataProvider] Konnte Titel nicht aus KI-Antwort extrahieren. Nutze lokalen Fallback.";
        processLocalHeuristic(m_currentRawQuery);
        return;
    }

    // Erfolgreiches KI-Ergebnis verpacken
    MediaMetadata masterMeta;
    masterMeta.providerName = providerName();
    masterMeta.title = extractedTitle;
    masterMeta.releaseDate = extractedYear;
    masterMeta.isSeries = m_isSeriesMode;

    qDebug() << "[AiMetadataProvider] KI-Ergebnis erfolgreich extrahiert - Titel:" << extractedTitle << "Jahr:" << extractedYear;
    emit resultReady(masterMeta);
}

// Automatische Registrierung für die Factory
REGISTER_METADATA_PROVIDER(AiMetadataProvider)