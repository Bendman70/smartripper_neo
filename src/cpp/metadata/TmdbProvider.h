#pragma once

#include "BaseMetadataProvider.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>

class TmdbProvider : public BaseMetadataProvider {
    Q_OBJECT
public:
    explicit TmdbProvider(QObject *parent = nullptr);
    ~TmdbProvider() override = default;

    void search(const QString &query, bool isSeries) override;
    void searchWithMaster(const MediaMetadata &masterMeta) override; // Autonomer Einstieg für den Aggregator
    QString providerName() const override { return "TMDb"; }

private slots:
    void onSearchReplyFinished(QNetworkReply *reply);

private:
    void executeCurrentStep();
    void fetchMovieDetails(int movieId);
    void fetchTvDetails(int tvId);
    QString getBearerToken() const;

    QNetworkAccessManager *m_manager;
    bool m_isCurrentSearchSeries = false;

    // Zustand für die interne, autonome Kaskade des Providers
    MediaMetadata m_masterMeta;
    int m_cascadeStep = 0;
};