#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <QStringList>

class MetadataAggregator;

class MetadataManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(QVariantList metadataProvidersModel READ metadataProvidersModel NOTIFY metadataCandidatesChanged)
    Q_PROPERTY(QVariantMap activeMetadataDetails READ activeMetadataDetails NOTIFY activeMetadataDetailsChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle WRITE setCurrentTitle NOTIFY currentTitleChanged)
    Q_PROPERTY(QStringList availableTitles READ availableTitles NOTIFY availableTitlesChanged)
    Q_PROPERTY(QVariantList seasonsModel READ seasonsModel NOTIFY seasonsModelChanged)

public:
    explicit MetadataManager(MetadataAggregator *aggregator, QObject *parent = nullptr);
    ~MetadataManager() override = default;

    Q_INVOKABLE QVariantList getMetadataCandidates() const;
    Q_INVOKABLE void selectMetadataCandidate(int index);
    Q_INVOKABLE void retryMetadataSearch(const QString &title, bool isSeries);
    Q_INVOKABLE void searchMetadataWithPreference(const QString &title, const QString &preferredProvider = "ofdb");
    Q_INVOKABLE void updateActiveMetadataTitle(const QString &title);

    Q_INVOKABLE QVariantList metadataProvidersModel() const;
    Q_INVOKABLE QVariantMap activeMetadataDetails() const;
    Q_INVOKABLE void selectProvider(int index);
    Q_INVOKABLE void updateAggregatorField(const QString &fieldName, const QString &value);

    Q_INVOKABLE void selectTitleIndex(int index);
    Q_INVOKABLE void refreshSeasonsModel();

    QVariantList seasonsModel() const { return m_seasonsModel; }

    QString currentTitle() const;
    void setCurrentTitle(const QString &title);
    QStringList availableTitles() const;
    void setAvailableTitles(const QStringList &titles);

signals:
    void metadataCandidatesChanged();
    void activeMetadataDetailsChanged();
    void suggestTitle(const QString &title);
    void currentTitleChanged();
    void availableTitlesChanged();
    void seasonsModelChanged();

private:
    MetadataAggregator *m_aggregator = nullptr;
    int m_selectedProviderIndex = -1;
    QString m_currentTitle;
    QStringList m_availableTitles;
    QVariantList m_seasonsModel;
};