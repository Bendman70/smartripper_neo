#pragma once

#include <QObject>
#include <QString>
#include <QNetworkRequest>
#include <QPointer>
#include <functional>
#include <QVector>
#include <QStringList>
#include "MetadataTypes.h"

class QNetworkReply;

class BaseMetadataProvider : public QObject {
    Q_OBJECT
public:
    explicit BaseMetadataProvider(QObject *parent = nullptr);
    virtual ~BaseMetadataProvider() = default;

    virtual void search(const QString &query, bool isSeries) = 0;
    virtual QString providerName() const = 0;

    // Standard-Implementierung für die Master-gestützte Suche
    virtual void searchWithMaster(const MediaMetadata &masterMeta);

    // Generationsgebundene Suche: Der Aggregator vergibt die Generation und
    // verwirft Antworten, die nicht mehr zur aktuellen Suche gehören.
    void startSearchWithMaster(const MediaMetadata &masterMeta, quint64 generation);
    virtual void cancelActiveSearch();
    quint64 searchGeneration() const { return m_searchGeneration; }
    bool isCurrentSearch(quint64 generation) const { return generation == m_searchGeneration; }
    bool usesGenerationGuardedResults() const { return m_usesGenerationGuardedResults; }

    // Factory-Typdefinition
    using CreatorFunc = std::function<BaseMetadataProvider*(QObject*)>;

    // Universeller Schalter, um jeden Provider ohne Code-Änderung an-/abzuschalten
    virtual bool isEnabled() const { return true; }

    static QVector<BaseMetadataProvider*> createAllProviders(QObject *parent);
    static bool registerProvider(CreatorFunc creator);

protected:
    QNetworkRequest createRequest(const QUrl &url) const;

    // Kaskaden-Hilfsmethoden
    virtual QStringList generateCascadeQueries(const MediaMetadata &masterMeta) const;
    virtual void executeNextCascadeStep();

// Interne Zustände für die erbenden Klassen
    QStringList m_cascadeQueries;
    int m_cascadeStep = 0;
    bool m_isCurrentSeries = false;
    MediaMetadata m_masterMeta;

    virtual void resetSearchState();
    QNetworkReply* trackReply(QNetworkReply *reply, quint64 generation);
    quint64 generationForReply(QNetworkReply *reply) const;
    bool isReplyCurrent(QNetworkReply *reply) const;
    void publishResult(const MediaMetadata &metadata, quint64 generation);
    void publishError(const QString &errorString, quint64 generation);

    signals:
    void resultReady(const MediaMetadata &metadata);
    void errorOccurred(const QString &errorString);
    void resultReadyForSearch(quint64 generation, const MediaMetadata &metadata);
    void errorOccurredForSearch(quint64 generation, const QString &errorString);

private:
    quint64 m_searchGeneration = 0;
    bool m_generationContextPrepared = false;
    bool m_usesGenerationGuardedResults = false;
    QList<QPointer<QNetworkReply>> m_activeReplies;

private:
    static QVector<CreatorFunc>& registry();
};

// Makro für die Selbstregistrierung
#define REGISTER_METADATA_PROVIDER(ClassName) static bool registered_##ClassName = BaseMetadataProvider::registerProvider([](QObject *parent) -> BaseMetadataProvider* { return new ClassName(parent);});