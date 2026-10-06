#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

class OfdbProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit OfdbProvider(QObject *parent = nullptr);
    ~OfdbProvider() override = default;

    void search(const QString &query, bool isSeries) override;
    void searchWithMaster(const MediaMetadata &masterMeta) override;
    QString providerName() const override { return "OFDb"; }

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    void executeCurrentStep();

    QNetworkAccessManager *m_manager;
    bool m_isCurrentSearchSeries = false;

    // Zustand für die interne, autonome Kaskade des Providers
    MediaMetadata m_masterMeta;
    int m_cascadeStep = 0;
};