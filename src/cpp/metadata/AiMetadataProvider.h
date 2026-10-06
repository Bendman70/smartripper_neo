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

private slots:
    void onAiResponseFinished(QNetworkReply *reply);

private:
    void processLocalHeuristic(const QString &rawQuery);

    QNetworkAccessManager *m_manager;
    bool m_isSeriesMode = false;
    QString m_currentRawQuery; // Speichert den aktuellen Query für den Fallback im Slot
    int m_retryCount = 0;
};