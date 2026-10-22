#include "SettingsManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariantMap>
#include <QSqlRecord>
#include <QCoreApplication>
#include <QFile>

SettingsManager::SettingsManager(QObject *parent) : QObject(parent) {
    m_db = QSqlDatabase::contains("qt_sql_default_connection")
    ? QSqlDatabase::database("qt_sql_default_connection")
    : QSqlDatabase::addDatabase("QSQLITE");

    if (!m_db.isOpen()) {
        QString dbPath;

#ifdef SOURCE_DIR
        dbPath = QString(SOURCE_DIR) + "/assets/database/settings.db";
#else
        dbPath = QCoreApplication::applicationDirPath() + "/settings.db";
#endif

        if (!QFile::exists(dbPath)) {
            dbPath = "settings.db";
        }

        m_db.setDatabaseName(dbPath);

        if (!m_db.open()) {
            qDebug() << qPrintable(tr("FEHLER: Konnte SQLite-Datenbank nicht öffnen unter: %1").arg(dbPath));
            qDebug() << "QSqlError:" << m_db.lastError().text();
        } else {
            qDebug() << qPrintable(tr(">>> Datenbank erfolgreich verbunden: %1").arg(dbPath));
        }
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
    if (!m_db.isOpen()) {
        return QVariant();
    }

    QSqlQuery query(m_db);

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

    QSqlQuery q(m_db);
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
    if (!m_db.isOpen()) {
        qWarning() << qPrintable(tr("Datenbank ist nicht geöffnet!"));
        return;
    }

    // Ermittle den definierten dataType aus der Datenbank für diese Einstellung
    QSqlQuery typeQuery(m_db);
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

    QSqlQuery q(m_db);
    q.prepare("UPDATE settings SET value = :val WHERE categoryKey = :cat AND settingKey = :key");
    q.bindValue(":val", stringVal);
    q.bindValue(":cat", categoryKey);
    q.bindValue(":key", settingKey);

    if (!q.exec()) {
        qWarning() << "setSetting failed:" << q.lastError().text();
    } else {
        emit settingsChanged();
    }
}

void SettingsManager::moveItemInChain(const QString &tableName, int id, bool moveUp, const QString &categoryKey) {
    // (Unverändert, verschiebt Elemente in der Kette)
    if (!m_db.isOpen()) return;
    // ...
}

void SettingsManager::moveSettingUp(int id) {
    QString catKey;
    QSqlQuery q(m_db);
    q.prepare("SELECT categoryKey FROM settings WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        catKey = q.value(0).toString();
    }
    moveItemInChain("settings", id, true, catKey);
    emit settingsChanged();
}

void SettingsManager::moveSettingDown(int id) {
    QString catKey;
    QSqlQuery q(m_db);
    q.prepare("SELECT categoryKey FROM settings WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        catKey = q.value(0).toString();
    }
    moveItemInChain("settings", id, false, catKey);
    emit settingsChanged();
}

void SettingsManager::moveCategoryUp(int id) {
    moveItemInChain("categories", id, true, QString());
    emit categoriesChanged();
}

void SettingsManager::moveCategoryDown(int id) {
    moveItemInChain("categories", id, false, QString());
    emit categoriesChanged();
}

void SettingsManager::saveSetting(const QString &key, const QString &value, const QString &categoryKey, const QString &description, const QString &uiPath, const QString &dataType) {
    QString cleanType = "string";
    QStringList allowedTypes = {"string", "int", "bool", "double", "optionset"};
    if (allowedTypes.contains(dataType)) {
        cleanType = dataType;
    }

    if (!m_db.isOpen()) {
        qWarning() << qPrintable(tr("Datenbank ist nicht geöffnet!"));
        return;
    }

    QSqlQuery q(m_db);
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
        emit settingsChanged();
    }
}