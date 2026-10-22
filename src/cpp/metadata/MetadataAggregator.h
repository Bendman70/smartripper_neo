#pragma once

#include <QObject>
#include <QList>
#include <QVariantList>
#include "BaseMetadataProvider.h"

class MetadataAggregator : public QObject {
    Q_OBJECT
public:
    explicit MetadataAggregator(QObject *parent = nullptr);
    ~MetadataAggregator() override;

    void addProvider(BaseMetadataProvider *provider);

    void searchMedia(const QString &rawQuery, bool isSeries);
    Q_INVOKABLE void searchManual(const QString &manualTitle, bool isSeries);

    bool isSearchFinished() const {
        return !m_waitingForAi && (m_receivedSlaveResponses >= m_expectedSlaveResponses || m_slaveProviders.isEmpty());
    }

    void reset();
    void setActiveCandidate(int index);

    // Getter für aggregierte Daten bzw. Einzeltitel-Kandidaten
    MediaMetadata getFinalMetadata() const { return m_activeMetadata; }
    MediaMetadata getAggregatedMetadata() const { return m_aggregatedMetadata; }
    MediaMetadata getCandidateMetadata(int index) const;

    QVariantList uiCandidatesVariant() const;
    void overrideActiveTitle(const QString &title);
    void overrideAggregatedMetadata(const MediaMetadata &meta);

signals:
    void bestMetadataSelected(const MediaMetadata &bestMetadata);
    void searchFailed(const QString &reason);
    void candidatesAvailable(const QVariantList &candidates);
    void metadataCandidatesChanged();
    void suggestTitleRequested(const QString &title);

private slots:
    void onProviderResultReady(const MediaMetadata &metadata);
    void onProviderError(const QString &errorString);

private:
    void executeSlaveSearch(const MediaMetadata &masterMeta);
    int calculateScore(const MediaMetadata &meta) const;
    void evaluateResults();
    bool isSameMedia(const MediaMetadata &base, const MediaMetadata &other) const;

    QList<MediaMetadata> m_uiCandidates;
    MediaMetadata m_activeMetadata;
    MediaMetadata m_aggregatedMetadata; // Hält den angereicherten Master-Datensatz inkl. User-Eingaben

    QList<BaseMetadataProvider*> m_slaveProviders;
    BaseMetadataProvider *m_aiProvider = nullptr;

    MediaMetadata m_masterMetadata;
    QList<MediaMetadata> m_collectedSlaveResults;

    bool m_waitingForAi = false;
    int m_expectedSlaveResponses = 0;
    int m_receivedSlaveResponses = 0;
    bool m_isSeriesMode = false;
};