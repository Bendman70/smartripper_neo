#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariant>
#include <QString>
#include <QSqlDatabase>
#include <qqml.h> // Wichtig für QML_SINGLETON

class SettingsManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON // Macht die Klasse als Singleton in QML verfügbar

public:
    // Singleton Factory Zugriff für QML (wichtig für QML_SINGLETON)
    static SettingsManager* create(QQmlEngine *engine, QJSEngine *scriptEngine) {
        Q_UNUSED(engine)
        Q_UNUSED(scriptEngine)
        return instance();
    }

    static SettingsManager* instance() {
        static SettingsManager instance;
        return &instance;
    }

    // Kopieren & Zuweisen verbieten
    SettingsManager(const SettingsManager&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;

    ~SettingsManager() = default;

    enum class DataType {
        String,
        Int,
        Bool,
        Double,
        Optionset
    };
    Q_ENUM(DataType)

    Q_INVOKABLE static QString dataTypeToString(DataType type) {
        switch (type) {
        case DataType::Int: return "int";
        case DataType::Bool: return "bool";
        case DataType::Double: return "double";
        case DataType::Optionset: return "optionset";
        case DataType::String:
        default: return "string";
        }
    }

    Q_INVOKABLE static DataType stringToDataType(const QString &str) {
        if (str == "int") return DataType::Int;
        if (str == "bool") return DataType::Bool;
        if (str == "double") return DataType::Double;
        if (str == "optionset") return DataType::Optionset;
        return DataType::String;
    }

    // Liefert einen Einstellungswert (als Instanzmethode)
    Q_INVOKABLE QVariant getSetting(const QString &categoryKey, const QString &settingKey = QString());

    // Liefert alle Kategorien sortiert nach der prev_item_id Kette
    Q_INVOKABLE QVariantList getCategories() const;

    // Liefert alle Einstellungen für eine Kategorie (oder alle, wenn categoryKey == "all")
    Q_INVOKABLE QVariantList getSettingsByCategory(const QString &categoryKey) const;

    // Setzt/Ändert den Wert einer bestehenden Einstellung (Schnelländerung)
    Q_INVOKABLE void setSetting(const QString &settingKey, const QString &value);

    // Speichert oder aktualisiert eine Einstellung inklusive Kategorie (aus dem Edit-Dialog)
    Q_INVOKABLE void saveSetting(const QString &key, const QString &value, const QString &categoryKey, const QString &description, const QString &uiPath, const QString &dataType);

    // Verschieben in der Kette (settings / hooks)
    Q_INVOKABLE void moveSettingUp(int id);
    Q_INVOKABLE void moveSettingDown(int id);

    // Optional: Verschieben in der Kategorien-Kette
    Q_INVOKABLE void moveCategoryUp(int id);
    Q_INVOKABLE void moveCategoryDown(int id);

signals:
    // Diese Signale werden von QML (über die Connections) abgefangen
    void settingsChanged();
    void categoriesChanged();

private:
    // Privater Konstruktor für Singleton
    explicit SettingsManager(QObject *parent = nullptr);

    QSqlDatabase m_db;

    // Interne Hilfsfunktionen
    void moveItemInChain(const QString &tableName, int id, bool moveUp, const QString &categoryKey);
    QVariantList fetchChain(const QString &baseQuery, const QString &categoryKeyFilter = QString()) const;
};