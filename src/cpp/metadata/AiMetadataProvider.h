#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

class AiMetadataProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit AiMetadataProvider(QObject *parent = nullptr);
    ~AiMetadataProvider() override = default;

    void search(const QString &rawQuery, bool isSeries) override;
    QString providerName() const override { return "AI-Master"; }

    bool isEnabled() const override {
        // Aktuell über den Master-Schalter komplett deaktiviert,
        // kann später via SettingsManager oder Feature-Flag wieder auf 'true' gesetzt werden.
        return false;
    }
protected:
    void resetSearchState() override;

private slots:
    void onAiResponseFinished(QNetworkReply *reply);

private:
    void processLocalHeuristic(const QString &rawQuery, quint64 generation);
    void executePostRequest(const QUrl &url, const QByteArray &jsonData, quint64 generation);

    QNetworkAccessManager *m_manager;
    bool m_isSeriesMode = false;
    QString m_currentRawQuery;
    int m_retryCount = 0;
    static const int MAX_RETRIES = 2;
};