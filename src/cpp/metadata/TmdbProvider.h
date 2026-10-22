#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

class TmdbProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit TmdbProvider(QObject *parent = nullptr);
    ~TmdbProvider() override = default;

    void search(const QString &query, bool isSeries) override;
    QString providerName() const override { return "TMDb"; }

private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_manager;
};