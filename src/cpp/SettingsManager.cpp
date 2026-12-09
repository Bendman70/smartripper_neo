#include "SettingsManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariantMap>
#include <QSqlRecord>
#include <QCoreApplication>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QThread>
#include <QUuid>
#include <QSettings>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QSet>

namespace {
QMutex g_databasePathMutex;
QString g_databasePathOverride;
QMutex g_secretPathMutex;
QString g_secretPathOverride;
const QString kMaskedSecret = QStringLiteral("********");
}

void SettingsManager::setDatabasePathOverride(const QString &path)
{
    QMutexLocker locker(&g_databasePathMutex);
    g_databasePathOverride = path;
}

QString SettingsManager::databasePathOverride()
{
    QMutexLocker locker(&g_databasePathMutex);
    return g_databasePathOverride;
}

void SettingsManager::setSecretConfigPathOverride(const QString &path)
{
    QMutexLocker locker(&g_secretPathMutex);
    g_secretPathOverride = path;
}

QString SettingsManager::secretConfigPathOverride()
{
    QMutexLocker locker(&g_secretPathMutex);
    return g_secretPathOverride;
}

bool SettingsManager::isSecretKey(const QString &settingKey)
{
    static const QSet<QString> secretKeys = {
        QStringLiteral("tmdb_api_key"),
        QStringLiteral("tmdb_api_token"),
        QStringLiteral("ai_api_key"),
        QStringLiteral("omdb_api_key")
    };
    return secretKeys.contains(settingKey);
}

bool SettingsManager::isSecretSetting(const QString &categoryKey, const QString &settingKey)
{
    Q_UNUSED(categoryKey)
    return isSecretKey(settingKey);
}

QString SettingsManager::maskedSecretValue()
{
    return kMaskedSecret;
}

QString SettingsManager::secretConfigPath()
{
    const QString overridePath = secretConfigPathOverride();
    if (!overridePath.isEmpty()) {
        return overridePath;
    }

    const QString testDatabase = databasePathOverride();
    if (!testDatabase.isEmpty()) {
        return QFileInfo(testDatabase).absolutePath() + QStringLiteral("/smartripper-test-secrets.ini");
    }

    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (configDir.isEmpty()) {
        configDir = QDir::homePath() + QStringLiteral("/.config/Smartripper_Neo");
    }
    return QDir(configDir).filePath(QStringLiteral("secrets.ini"));
}

QString SettingsManager::runtimeSecretValue(const QString &settingKey)
{
    if (!isSecretKey(settingKey)) {
        return QString();
    }

    const QString upperKey = settingKey.toUpper();
    const QStringList environmentNames = {
        QStringLiteral("SMARTRIPPER_") + upperKey,
        upperKey
    };
    for (const QString &name : environmentNames) {
        if (qEnvironmentVariableIsSet(name.toUtf8().constData())) {
            return qEnvironmentVariable(name.toUtf8().constData());
        }
    }

    QSettings secretStore(secretConfigPath(), QSettings::IniFormat);
    return secretStore.value(QStringLiteral("src/") + settingKey).toString();
}

bool SettingsManager::storeRuntimeSecret(const QString &settingKey, const QString &value)
{
    if (!isSecretKey(settingKey)) {
        return false;
    }

    const QString path = secretConfigPath();
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        qWarning() << "SettingsManager: Konnte Secret-Verzeichnis nicht erstellen:" << info.absolutePath();
        return false;
    }

    QSettings secretStore(path, QSettings::IniFormat);
    const QString key = QStringLiteral("src/") + settingKey;
    if (value.isEmpty()) {
        secretStore.remove(key);
    } else {
        secretStore.setValue(key, value);
    }
    secretStore.sync();

    QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    return secretStore.status() == QSettings::NoError;
}

SettingsManager::SettingsManager(QObject *parent) : QObject(parent)
{
    m_ownerThread = QThread::currentThread();

    m_db = QSqlDatabase::contains("qt_sql_default_connection")
    ? QSqlDatabase::database("qt_sql_default_connection")
    : QSqlDatabase::addDatabase("QSQLITE");

    if (!m_db.isOpen()) {
        QString dbPath = databasePathOverride();

        if (dbPath.isEmpty()) {
#ifdef SOURCE_DIR
            dbPath = QString(SOURCE_DIR) + "/assets/database/settings.db";
#else
            dbPath = QCoreApplication::applicationDirPath() + "/settings.db";
#endif
        }

        if (!QFile::exists(dbPath)) {
            dbPath = "settings.db";
        }

        m_databasePath = dbPath;
        m_db.setDatabaseName(m_databasePath);
        m_db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");

        if (!m_db.open()) {
            qDebug() << qPrintable(tr("FEHLER: Konnte SQLite-Datenbank nicht öffnen unter: %1").arg(m_databasePath));
            qDebug() << "QSqlError:" << m_db.lastError().text();
        } else {
            qDebug() << qPrintable(tr(">>> Datenbank erfolgreich verbunden: %1").arg(m_databasePath));
        }
    } else {
        m_databasePath = m_db.databaseName();
    }
}

QSqlDatabase SettingsManager::databaseForCurrentThread() const
{
    if (QThread::currentThread() == m_ownerThread) {
        return m_db;
    }

    struct ThreadConnection {
        QSqlDatabase database;
        QString connectionName;

        ~ThreadConnection() {
            if (!connectionName.isEmpty() && QCoreApplication::instance()) {
                database.close();
                database = QSqlDatabase();
                QSqlDatabase::removeDatabase(connectionName);
            }
        }
    };

    static thread_local ThreadConnection threadConnection;

    if (!threadConnection.database.isValid()) {
        threadConnection.connectionName = QStringLiteral("smartripper_settings_%1")
                                              .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
        threadConnection.database = QSqlDatabase::addDatabase("QSQLITE", threadConnection.connectionName);
        threadConnection.database.setDatabaseName(m_databasePath);
        threadConnection.database.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");

        if (!threadConnection.database.open()) {
            qWarning() << "SettingsManager: Konnte Thread-Verbindung nicht öffnen:"
                       << threadConnection.database.lastError().text();
        }
    }

    return threadConnection.database;
}

void SettingsManager::emitSettingsChanged()
{
    if (QThread::currentThread() == m_ownerThread) {
        emit settingsChanged();
    } else {
        QMetaObject::invokeMethod(this, [this]() {
            emit settingsChanged();
        }, Qt::QueuedConnection);
    }
}

void SettingsManager::emitCategoriesChanged()
{
    if (QThread::currentThread() == m_ownerThread) {
        emit categoriesChanged();
    } else {
        QMetaObject::invokeMethod(this, [this]() {
            emit categoriesChanged();
        }, Qt::QueuedConnection);
    }
}

/**
 * @brief Konvertiert einen Datenbankwert typsicher in den entsprechenden Qt-Datentyp.
 */
QVariant SettingsManager::convertToTypedVariant(const QVariant &rawValue, const QString &dataType) {
    if (rawValue.isNull()) return QVariant();

    QString type = dataType.toLower().trimmed();
    if (type == "int") {
        return rawValue.toInt();
    } else if (type == "bool") {
        if (rawValue.typeId() == QMetaType::Bool) return rawValue.toBool();
        QString s = rawValue.toString().trimmed().toLower();
        return (s == "true" || s == "1" || s == "yes" || s == "on");
    } else if (type == "double") {
        return rawValue.toDouble();
    } else if (type == "string" || type == "optionset") {
        return rawValue.toString();
    }
    return rawValue;
}

QVariant SettingsManager::getSetting(const QString &categoryKey, const QString &settingKey) {
    if (isSecretSetting(categoryKey, settingKey)) {
        return runtimeSecretValue(settingKey);
    }

    QSqlDatabase db = databaseForCurrentThread();
    if (!db.isOpen()) {
        return QVariant();
    }

    QSqlQuery query(db);

    if (!settingKey.isEmpty() && !categoryKey.isEmpty()) {
        query.prepare("SELECT value, dataType FROM settings WHERE categoryKey = ? AND settingKey = ?");
        query.addBindValue(categoryKey);
        query.addBindValue(settingKey);
    } else if (!categoryKey.isEmpty()) {
        query.prepare("SELECT value, dataType FROM settings WHERE categoryKey = ?");
        query.addBindValue(categoryKey);
    }

    if (query.exec() && query.next()) {
        QVariant rawValue = query.value(0);
        QString dataType = query.value(1).toString();
        return convertToTypedVariant(rawValue, dataType);
    }

    return QVariant();
}

QVariantList SettingsManager::fetchChain(const QString &baseQuery, const QString &categoryKeyFilter) const {
    QVariantList list;

    QString innerQuery = baseQuery;
    if (!categoryKeyFilter.isEmpty() && categoryKeyFilter != "all") {
        innerQuery = QString("SELECT * FROM (%1) WHERE category_key = '%2'").arg(baseQuery, categoryKeyFilter);
    }

    QString sql = QString(R"(
        WITH RECURSIVE chain(id, key, description, category_key, setting_key, ui_path, value, data_type, prev_item_id, depth) AS (
            SELECT id, key, description, category_key, setting_key, ui_path, value, data_type, prev_item_id, 0
            FROM (%1)
            WHERE prev_item_id IS NULL OR prev_item_id NOT IN (SELECT id FROM (%1))
            UNION ALL
            SELECT e.id, e.key, e.description, e.category_key, e.setting_key, e.ui_path, e.value, e.data_type, e.prev_item_id, c.depth + 1
            FROM (%1) e
            JOIN chain c ON e.prev_item_id = c.id
        )
        SELECT id, key, description, category_key, setting_key, ui_path, value, data_type, prev_item_id FROM chain;
    )").arg(innerQuery);

    QSqlDatabase db = databaseForCurrentThread();
    QSqlQuery q(db);
    if (q.exec(sql)) {
        while (q.next()) {
            QVariantMap map;
            map["id"] = q.value("id");
            if (q.record().indexOf("key") != -1 && !q.value("key").isNull()) map["key"] = q.value("key");
            if (q.record().indexOf("category_key") != -1 && !q.value("category_key").isNull()) map["categoryKey"] = q.value("category_key");
            if (q.record().indexOf("setting_key") != -1 && !q.value("setting_key").isNull()) map["settingKey"] = q.value("setting_key");
            if (q.record().indexOf("description") != -1 && !q.value("description").isNull()) map["description"] = q.value("description");
            if (q.record().indexOf("ui_path") != -1 && !q.value("ui_path").isNull()) map["uiPath"] = q.value("ui_path");

            // Typgerechte Konvertierung des Wertes basierend auf dataType
            if (q.record().indexOf("value") != -1 && !q.value("value").isNull()) {
                QVariant rawVal = q.value("value");
                QString dtype = (q.record().indexOf("data_type") != -1 && !q.value("data_type").isNull()) ? q.value("data_type").toString() : "string";
                map["value"] = convertToTypedVariant(rawVal, dtype);
            }

            if (q.record().indexOf("data_type") != -1 && !q.value("data_type").isNull()) {
                map["dataType"] = q.value("data_type");
            }

            map["prev_item_id"] = q.value("prev_item_id");

            const QString settingKey = map.value(QStringLiteral("settingKey")).toString();
            const QString categoryKey = map.value(QStringLiteral("categoryKey")).toString();
            if (isSecretSetting(categoryKey, settingKey)) {
                const bool configured = !runtimeSecretValue(settingKey).isEmpty();
                map[QStringLiteral("isSecret")] = true;
                map[QStringLiteral("hasValue")] = configured;
                map[QStringLiteral("value")] = configured ? maskedSecretValue() : QString();
            }

            list.append(map);
        }
    } else {
        qWarning() << "fetchChain error:" << q.lastError().text();
    }
    return list;
}

QVariantList SettingsManager::getCategories() const {
    return fetchChain("SELECT id, key, description, NULL as category_key, NULL as setting_key, NULL as ui_path, NULL as value, NULL as data_type, prev_item_id FROM categories");
}

QVariantList SettingsManager::getSettingsByCategory(const QString &categoryKey) const {
    QString baseSQL = "SELECT id, NULL as key, description, categoryKey as category_key, settingKey as setting_key, uiPath as ui_path, value, dataType as data_type, prev_item_id FROM settings";

    if (categoryKey == "all" || categoryKey.isEmpty()) {
        return fetchChain(baseSQL, QString());
    } else {
        return fetchChain(baseSQL, categoryKey);
    }
}

void SettingsManager::setSetting(const QString &categoryKey, const QString &settingKey, const QVariant &value) {
    if (isSecretSetting(categoryKey, settingKey)) {
        if (storeRuntimeSecret(settingKey, value.toString())) {
            emitSettingsChanged();
        }
        return;
    }

    QSqlDatabase db = databaseForCurrentThread();
    if (!db.isOpen()) {
        qWarning() << qPrintable(tr("Datenbank ist nicht geöffnet!"));
        return;
    }

    // Ermittle den definierten dataType aus der Datenbank für diese Einstellung
    QSqlQuery typeQuery(db);
    typeQuery.prepare("SELECT dataType FROM settings WHERE categoryKey = :cat AND settingKey = :key");
    typeQuery.bindValue(":cat", categoryKey);
    typeQuery.bindValue(":key", settingKey);

    QString dataType = "string";
    if (typeQuery.exec() && typeQuery.next()) {
        dataType = typeQuery.value(0).toString();
    }

    // Bereite den Wert passend zum Speichern auf (z. B. Bool in String-Repräsentation)
    QString stringVal;
    QString type = dataType.toLower().trimmed();
    if (type == "bool") {
        stringVal = value.toBool() ? "true" : "false";
    } else {
        stringVal = value.toString();
    }

    QSqlQuery q(db);
    q.prepare("UPDATE settings SET value = :val WHERE categoryKey = :cat AND settingKey = :key");
    q.bindValue(":val", stringVal);
    q.bindValue(":cat", categoryKey);
    q.bindValue(":key", settingKey);

    if (!q.exec()) {
        qWarning() << "setSetting failed:" << q.lastError().text();
    } else {
        emitSettingsChanged();
    }
}

void SettingsManager::moveItemInChain(const QString &tableName, int id, bool moveUp, const QString &categoryKey) {
    // (Unverändert, verschiebt Elemente in der Kette)
    if (!databaseForCurrentThread().isOpen()) return;
    // ...
}

void SettingsManager::moveSettingUp(int id) {
    QString catKey;
    QSqlDatabase db = databaseForCurrentThread();
    QSqlQuery q(db);
    q.prepare("SELECT categoryKey FROM settings WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        catKey = q.value(0).toString();
    }
    moveItemInChain("settings", id, true, catKey);
    emitSettingsChanged();
}

void SettingsManager::moveSettingDown(int id) {
    QString catKey;
    QSqlDatabase db = databaseForCurrentThread();
    QSqlQuery q(db);
    q.prepare("SELECT categoryKey FROM settings WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        catKey = q.value(0).toString();
    }
    moveItemInChain("settings", id, false, catKey);
    emitSettingsChanged();
}

void SettingsManager::moveCategoryUp(int id) {
    moveItemInChain("categories", id, true, QString());
    emitCategoriesChanged();
}

void SettingsManager::moveCategoryDown(int id) {
    moveItemInChain("categories", id, false, QString());
    emitCategoriesChanged();
}

void SettingsManager::saveSetting(const QString &key, const QString &value, const QString &categoryKey, const QString &description, const QString &uiPath, const QString &dataType) {
    if (isSecretSetting(categoryKey, key)) {
        if (storeRuntimeSecret(key, value)) {
            emitSettingsChanged();
        }
        return;
    }

    QString cleanType = "string";
    QStringList allowedTypes = {"string", "int", "bool", "double", "optionset"};
    if (allowedTypes.contains(dataType)) {
        cleanType = dataType;
    }

    QSqlDatabase db = databaseForCurrentThread();
    if (!db.isOpen()) {
        qWarning() << qPrintable(tr("Datenbank ist nicht geöffnet!"));
        return;
    }

    QSqlQuery q(db);
    q.prepare(R"(
        INSERT INTO settings (settingKey, categoryKey, description, uiPath, value, dataType)
        VALUES (:key, :category, :desc, :uiPath, :val, :dtype)
        ON CONFLICT(settingKey) DO UPDATE SET
            categoryKey = :category,
            description = :desc,
            uiPath = :uiPath,
            value = :val,
            dataType = :dtype;
    )");

    q.bindValue(":key", key);
    q.bindValue(":category", categoryKey);
    q.bindValue(":desc", description);
    q.bindValue(":uiPath", uiPath);
    q.bindValue(":val", value);
    q.bindValue(":dtype", cleanType);

    if (!q.exec()) {
        qWarning() << "Fehler beim Speichern des Settings:" << q.lastError().text();
    } else {
        emitSettingsChanged();
    }
}