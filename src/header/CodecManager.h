#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonObject>
#include <QJsonDocument>
#include "SettingsManager.h"

class CodecManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList availableCodecs READ availableCodecs NOTIFY availableCodecsChanged)

public:
    explicit CodecManager(QObject *parent = nullptr);

    QVariantList availableCodecs() const;

    // QML Invokables für Stream-Zuweisung
    Q_INVOKABLE void loadCodecsForStreamType(const QString &streamType);
    Q_INVOKABLE QVariantMap getCodecDetails(const QString &codecId) const;

    // Einstellungen-Integration
    Q_INVOKABLE QJsonObject loadProfileFromSettings() const;
    Q_INVOKABLE void saveProfileToSettings(const QJsonObject &profileObj) const;

signals:
    void availableCodecsChanged();

private:
    QVariantList m_availableCodecs;
    QString m_currentStreamType;
};