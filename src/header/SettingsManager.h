#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariant>
#include <QString>
#include <QSqlDatabase>
#include <QThread>
#include <qqml.h> // Wichtig für QML_SINGLETON

/**
 * @class SettingsManager
 * @brief Verwaltet die globale Anwendungskonfiguration, Kategorien und Einstellungen über eine SQLite-Datenbank.
 *
 * Der SettingsManager stellt typsichere Lese- und Schreiboperationen bereit, berücksichtigt
 * datenbankseitig definierte Datentypen (Int, Bool, Double, String, Optionset) und ist als
 * QML-Singleton registriert.
 */
class SettingsManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    /**
     * @brief Singleton Factory-Zugriff für QML.
     */
    static SettingsManager* create(QQmlEngine *engine, QJSEngine *scriptEngine) {
        Q_UNUSED(engine)
        Q_UNUSED(scriptEngine)
        return instance();
    }

    /**
     * @brief Liefert die globale Instanz des SettingsManagers.
     */
    static SettingsManager* instance() {
        static SettingsManager instance;
        return &instance;
    }

    SettingsManager(const SettingsManager&) = delete;
    SettingsManager& operator=(const SettingsManager&) = delete;

    ~SettingsManager() = default;

    /**
     * @brief Setzt vor dem ersten instance()-Aufruf einen alternativen DB-Pfad (Tests).
     */
    static void setDatabasePathOverride(const QString &path);
    static QString databasePathOverride();

    /// Alternative Ablage für lokale Laufzeit-Secrets (Tests).
    static void setSecretConfigPathOverride(const QString &path);
    static QString secretConfigPathOverride();

    /// Bekannte Secret-Schlüssel werden nie aus der versionierten Settings-DB gelesen.
    static bool isSecretKey(const QString &settingKey);
    static bool isSecretSetting(const QString &categoryKey, const QString &settingKey);
    static QString maskedSecretValue();

    /// Unterstützte Datentypen für Konfigurationswerte
    enum class DataType {
        String,
        Int,
        Bool,
        Double,
        Optionset
    };
    Q_ENUM(DataType)

    /**
     * @brief Konvertiert ein DataType-Enum in einen String.
     */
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

    /**
     * @brief Konvertiert einen String in ein DataType-Enum.
     */
    Q_INVOKABLE static DataType stringToDataType(const QString &str) {
        if (str == "int") return DataType::Int;
        if (str == "bool") return DataType::Bool;
        if (str == "double") return DataType::Double;
        if (str == "optionset") return DataType::Optionset;
        return DataType::String;
    }

    /**
     * @brief Liefert einen Einstellungswerttypsicher basierend auf dem DB-Datentyp.
     * @param categoryKey Kategorie-Schlüssel
     * @param settingKey Einstellungs-Schlüssel
     * @return QVariant im korrekten Zieldatentyp
     */
    Q_INVOKABLE QVariant getSetting(const QString &categoryKey, const QString &settingKey = QString());

    /**
     * @brief Liefert alle Kategorien sortiert nach der Verknüpfungskette.
     */
    Q_INVOKABLE QVariantList getCategories() const;

    /**
     * @brief Liefert alle Einstellungen für eine Kategorie (oder alle, wenn categoryKey == "all").
     */
    Q_INVOKABLE QVariantList getSettingsByCategory(const QString &categoryKey) const;

    /**
     * @brief Setzt oder ändert den Wert einer bestehenden Einstellung (3-Parameter-Variante).
     * @param categoryKey Kategorie-Schlüssel
     * @param settingKey Einstellungs-Schlüssel
     * @param value Neuer Wert (wird typgerecht konvertiert)
     */
    Q_INVOKABLE void setSetting(const QString &categoryKey, const QString &settingKey, const QVariant &value);

    /**
     * @brief Speichert oder aktualisiert eine Einstellung inklusive Metadaten (aus dem Edit-Dialog).
     */
    Q_INVOKABLE void saveSetting(const QString &key, const QString &value, const QString &categoryKey, const QString &description, const QString &uiPath, const QString &dataType);

    // Ketten-Verschiebungen für UI und Sortierung
    Q_INVOKABLE void moveSettingUp(int id);
    Q_INVOKABLE void moveSettingDown(int id);
    Q_INVOKABLE void moveCategoryUp(int id);
    Q_INVOKABLE void moveCategoryDown(int id);

signals:
    /// Signalisiert, dass sich Einstellungen geändert haben
    void settingsChanged();
    /// Signalisiert, dass sich Kategorien geändert haben
    void categoriesChanged();

private:
    explicit SettingsManager(QObject *parent = nullptr);

    QSqlDatabase m_db; ///< SQLite-Datenbankverbindung des Owner-Threads
    QThread *m_ownerThread = nullptr;
    QString m_databasePath;

    QSqlDatabase databaseForCurrentThread() const;
    void emitSettingsChanged();
    void emitCategoriesChanged();

    /// Interne Hilfsfunktion zum Verschieben von Elementen in verketteten Listen
    void moveItemInChain(const QString &tableName, int id, bool moveUp, const QString &categoryKey);

    /// Lädt verkettete Listen aus der Datenbank
    QVariantList fetchChain(const QString &baseQuery, const QString &categoryKeyFilter = QString()) const;

    /// Konvertiert einen Rohwert aus der DB in den durch dataType definierten Typ
    static QVariant convertToTypedVariant(const QVariant &rawValue, const QString &dataType);

    static QString runtimeSecretValue(const QString &settingKey);
    static bool storeRuntimeSecret(const QString &settingKey, const QString &value);
    static QString secretConfigPath();
};