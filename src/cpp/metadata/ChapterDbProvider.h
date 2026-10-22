#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

class ChapterDbProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit ChapterDbProvider(QObject *parent = nullptr);
    ~ChapterDbProvider() override = default;

    void search(const QString &query, bool isSeries) override;
    QString providerName() const override { return "ChapterDb"; }

private slots:
    void onNetworkReplyFinished(QNetworkReply *reply);

private:
    QNetworkAccessManager *m_manager;
};