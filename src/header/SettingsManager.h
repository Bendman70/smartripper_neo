#pragma once

#include <QObject>
#include <QVariantList>
#include <QString>
#include <QSqlDatabase>

class SettingsManager : public QObject {
    Q_OBJECT
public:
    explicit SettingsManager(QObject *parent = nullptr);
    ~SettingsManager() = default;

    enum class DataType {
        String,
        Int,
        Bool,
        Double,
        Optionset
    };
    Q_ENUM(DataType)

    // Hilfsfunktion zur Umwandlung von String zu Enum (mit Fallback auf String)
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

    // Liefert alle Kategorien sortiert nach der prev_item_id Kette
    Q_INVOKABLE QVariantList getCategories() const;

    // Liefert alle Einstellungen/Hooks für eine Kategorie (oder alle, wenn categoryKey == "all")
    Q_INVOKABLE QVariantList getHooksByCategory(const QString &categoryKey) const;

    // Setzt/Ändert den Wert einer bestehenden Einstellung (Schnelländerung)
    Q_INVOKABLE void setSetting(const QString &settingKey, const QString &value);

    // NEU: Speichert oder aktualisiert eine Einstellung inklusive Kategorie (aus dem Edit-Dialog)
    Q_INVOKABLE void saveSetting(const QString &key, const QString &value, const QString &categoryKey, const QString &description, const QString &uiPath, const QString &dataType);

    // Verschieben in der Kette (settings / hooks)
    Q_INVOKABLE void moveHookUp(int id);
    Q_INVOKABLE void moveHookDown(int id);

    // Optional: Verschieben in der Kategorien-Kette
    Q_INVOKABLE void moveCategoryUp(int id);
    Q_INVOKABLE void moveCategoryDown(int id);

private:
    QSqlDatabase m_db;

    // Interne Hilfsfunktionen für das Verkettungs-Verschieben (prev_item_id Logik)
    void moveItemInChain(const QString &tableName, int id, bool moveUp, const QString &categoryKey);
    QVariantList fetchChain(const QString &baseQuery, const QString &categoryKeyFilter = QString()) const;
};