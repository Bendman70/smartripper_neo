#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

class OmdbProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit OmdbProvider(QObject *parent = nullptr);
    ~OmdbProvider() override = default;

    void search(const QString &query, bool isSeries) override;
    void searchWithMaster(const MediaMetadata &masterMeta) override; // Autonomer Einstieg für den Aggregator
    QString providerName() const override { return "OMDb"; }

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    void executeCurrentStep();

    QNetworkAccessManager *m_manager;
    QString m_apiKey;

    // Zustand für die interne, autonome Kaskade des Providers
    MediaMetadata m_masterMeta;
    int m_cascadeStep = 0;
};