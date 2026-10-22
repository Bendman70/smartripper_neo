#pragma once

#include <QObject>
#include <QString>
#include <QNetworkRequest>
#include <functional>
#include <QVector>
#include <QStringList>
#include "MetadataTypes.h"

class BaseMetadataProvider : public QObject {
    Q_OBJECT
public:
    explicit BaseMetadataProvider(QObject *parent = nullptr);
    virtual ~BaseMetadataProvider() = default;

    virtual void search(const QString &query, bool isSeries) = 0;
    virtual QString providerName() const = 0;

    // Standard-Implementierung für die Master-gestützte Suche
    virtual void searchWithMaster(const MediaMetadata &masterMeta);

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

signals:
    void resultReady(const MediaMetadata &metadata);
    void errorOccurred(const QString &errorString);

private:
    static QVector<CreatorFunc>& registry();
};

// Makro für die Selbstregistrierung
#define REGISTER_METADATA_PROVIDER(ClassName) static bool registered_##ClassName = BaseMetadataProvider::registerProvider([](QObject *parent) -> BaseMetadataProvider* { return new ClassName(parent);});