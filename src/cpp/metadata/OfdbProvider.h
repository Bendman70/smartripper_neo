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
    // searchWithMaster wird komplett von BaseMetadataProvider geerbt!
    QString providerName() const override { return "OFDb"; }

private slots:
    void onReplyFinished(QNetworkReply *reply);

protected:
    void resetSearchState() override;

private:
    QNetworkAccessManager *m_manager;
    MediaMetadata m_cachedMeta;
};