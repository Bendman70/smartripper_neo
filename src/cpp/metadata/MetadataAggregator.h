#pragma once

#include <QObject>
#include <QList>
#include "BaseMetadataProvider.h"

class MetadataAggregator : public QObject {
    Q_OBJECT
public:
    explicit MetadataAggregator(QObject *parent = nullptr);
    ~MetadataAggregator() override = default;

    void addProvider(BaseMetadataProvider *provider);

    // Startet den Prozess mit einem rohen Eingangswert (z.B. DVD-Label oder manueller Titel)
    void searchMedia(const QString &rawQuery, bool isSeries);

    MediaMetadata getFinalMetadata() const;
    bool isSearchFinished() const { return !m_waitingForAi && (m_receivedSlaveResponses >= m_expectedSlaveResponses || m_slaveProviders.isEmpty()); }

    void reset();

signals:
    void bestMetadataSelected(const MediaMetadata &bestMetadata);
    void searchFailed(const QString &reason);

private slots:
    void onProviderResultReady(const MediaMetadata &metadata);
    void onProviderError(const QString &errorString);

private:
    void executeSlaveSearch(const MediaMetadata &aiMaster);
    int calculateScore(const MediaMetadata &meta) const;
    void evaluateResults();

    QList<BaseMetadataProvider*> m_slaveProviders;
    BaseMetadataProvider *m_aiProvider = nullptr; // Spezieller AI-Master

    MediaMetadata m_masterMetadata; // Das definitive Master-Objekt vom AI-Provider
    QList<MediaMetadata> m_collectedSlaveResults;

    bool m_waitingForAi = false;
    int m_expectedSlaveResponses = 0;
    int m_receivedSlaveResponses = 0;
    bool m_isSeriesMode = false;
};