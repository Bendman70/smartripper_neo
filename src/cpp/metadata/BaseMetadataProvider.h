#pragma once

#include <QObject>
#include <QString>
#include <QNetworkRequest>
#include <functional>
#include <QVector>
#include "MetadataTypes.h"

class BaseMetadataProvider : public QObject {
    Q_OBJECT
public:
    explicit BaseMetadataProvider(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~BaseMetadataProvider() = default;

    virtual void search(const QString &query, bool isSeries) = 0;
    virtual QString providerName() const = 0;

    // Virtuelle Methode für die Master-gestützte, autonome Suche (mit Standard-Fallback)
    virtual void searchWithMaster(const MediaMetadata &masterMeta) {
        // Standard-Fallback: Nutzt einfach den bereinigten Titel aus dem Master-Objekt
        search(masterMeta.title, masterMeta.isSeries);
    }

    // Factory-Typdefinition
    using CreatorFunc = std::function<BaseMetadataProvider*(QObject*)>;

    // Statische Methode, um alle registrierten Provider zu erzeugen
    static QVector<BaseMetadataProvider*> createAllProviders(QObject *parent) {
        QVector<BaseMetadataProvider*> providers;
        for (const auto &creator : registry()) {
            if (creator) {
                providers.append(creator(parent));
            }
        }
        return providers;
    }

    // Hilfsfunktion zur Selbstregistrierung der Kindklassen
    static bool registerProvider(CreatorFunc creator) {
        registry().append(creator);
        return true;
    }

protected:

    QNetworkRequest createRequest(const QUrl &url) const {
        QNetworkRequest request(url);
        request.setTransferTimeout(5000);
        return request;
    }

signals:
    void resultReady(const MediaMetadata &metadata);
    void errorOccurred(const QString &errorString);

private:
    static QVector<CreatorFunc>& registry() {
        static QVector<CreatorFunc> inst;
        return inst;
    }
};

// Ein praktisches Makro, das du in jeder Provider-C++-Datei nutzen kannst
#define REGISTER_METADATA_PROVIDER(ClassName) \
static bool registered_##ClassName = BaseMetadataProvider::registerProvider([](QObject *parent) -> BaseMetadataProvider* { \
        return new ClassName(parent); \
});
