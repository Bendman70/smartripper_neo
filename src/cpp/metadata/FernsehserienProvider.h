#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>

class FernsehserienProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit FernsehserienProvider(QObject *parent = nullptr);
    ~FernsehserienProvider() override = default;

    void search(const QString &query, bool isSeries) override;
    QString providerName() const override { return "Fernsehserien.de"; }

private slots:
    void onReplyFinished(QNetworkReply *reply);

protected:
    void resetSearchState() override;

private:
    QNetworkAccessManager *m_manager;
    enum ParseState {
        StateSearch,
        StateDetail,
        StateEpisodesGuide
    };
    ParseState m_currentState = StateSearch;
    MediaMetadata m_cachedMeta;
    QString m_currentSearchQuery; // Speichert den aktuellen Suchbegriff für onReplyFinished
};