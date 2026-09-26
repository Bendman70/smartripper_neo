#include "SettingsManager.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QVariantMap>
#include <QSqlRecord>
#include <QCoreApplication>
#include <QFile>

SettingsManager::SettingsManager(QObject *parent) : QObject(parent) {
    // Wir weisen das Ergebnis direkt der Member-Variable m_db zu!
    m_db = QSqlDatabase::contains("qt_sql_default_connection")
               ? QSqlDatabase::database("qt_sql_default_connection")
               : QSqlDatabase::addDatabase("QSQLITE");

    if (!m_db.isOpen()) {
        QString dbPath = QCoreApplication::applicationDirPath() + "/settings.db";

        if (!QFile::exists(dbPath)) {
            dbPath = "settings.db";
        }

        m_db.setDatabaseName(dbPath);

        if (!m_db.open()) {
            qDebug() << "FEHLER: Konnte SQLite-Datenbank nicht öffnen unter:" << dbPath;
            qDebug() << "QSqlError:" << m_db.lastError().text();
        } else {
            qDebug() << "Erfolgreich mit Datenbank verbunden:" << dbPath;
        }
    }

    // Hier ebenfalls m_db verwenden
    QSqlQuery tableQuery(m_db);
    if (tableQuery.exec("SELECT name FROM sqlite_master WHERE type='table';")) {
        QStringList tables;
        while (tableQuery.next()) {
            tables.append(tableQuery.value(0).toString());
        }
        qDebug() << ">>> Vorhandene Tabellen in der Datenbank:" << tables;
    } else {
        qDebug() << ">>> Fehler beim Abfragen der Tabellen:" << tableQuery.lastError().text();
    }
}

// Hilfsfunktion: Holt eine verkettete Liste gefiltert nach optionalem categoryKey
QVariantList SettingsManager::fetchChain(const QString &baseQuery, const QString &categoryKeyFilter) const {
    QVariantList list;

    QString innerQuery = baseQuery;
    if (!categoryKeyFilter.isEmpty() && categoryKeyFilter != "all") {
        innerQuery = QString("SELECT * FROM (%1) WHERE category_key = '%2'").arg(baseQuery, categoryKeyFilter);
    }

    QString sql = QString(R"(
        WITH RECURSIVE chain(id, key, description, category_key, setting_key, ui_path, value, prev_item_id, depth) AS (
            SELECT id, key, description, category_key, setting_key, ui_path, value, prev_item_id, 0
            FROM (%1)
            WHERE prev_item_id IS NULL OR prev_item_id NOT IN (SELECT id FROM (%1))
            UNION ALL
            SELECT e.id, e.key, e.description, e.category_key, e.setting_key, e.ui_path, e.value, e.prev_item_id, c.depth + 1
            FROM (%1) e
            JOIN chain c ON e.prev_item_id = c.id
        )
        SELECT id, key, description, category_key, setting_key, ui_path, value, prev_item_id FROM chain;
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
            if (q.record().indexOf("value") != -1 && !q.value("value").isNull()) map["value"] = q.value("value");
            map["prev_item_id"] = q.value("prev_item_id");
            list.append(map);
        }
    } else {
        qWarning() << "fetchChain error:" << q.lastError().text();
    }
    return list;
}

QVariantList SettingsManager::getCategories() const {
    QVariantList list = fetchChain("SELECT id, key, description, NULL as category_key, NULL as setting_key, NULL as ui_path, NULL as value, prev_item_id FROM categories");

    qDebug() << "=== DEBUG getCategories() START ===";
    qDebug() << "Anzahl gefundener Kategorien in DB:" << list.size();

    for(auto &itemRef : list) {
        QVariantMap map = itemRef.toMap();
        QString key = map["key"].toString();
        QString desc = map["description"].toString();

        qDebug() << "ROHDATEN aus DB -> Key:" << key << "| Description Spalte:" << desc;

        if (desc.isEmpty()) {
            desc = key;
            if (!desc.isEmpty()) {
                desc[0] = desc[0].toUpper();
            }
            map["description"] = desc;
        }

        itemRef = map;
        qDebug() << "FINAL an QML -> Key:" << key << "| Desc gesendet:" << map["description"].toString();
    }
    qDebug() << "=== DEBUG getCategories() END ===";

    return list;
}

QVariantList SettingsManager::getHooksByCategory(const QString &categoryKey) const {
    QString baseSQL = "SELECT id, NULL as key, description, categoryKey as category_key, settingKey as setting_key, uiPath as ui_path, value, prev_item_id FROM settings";

    if (categoryKey == "all" || categoryKey.isEmpty()) {
        return fetchChain(baseSQL, QString());
    } else {
        return fetchChain(baseSQL, categoryKey);
    }
}

void SettingsManager::setSetting(const QString &settingKey, const QString &value) {
    QSqlQuery q(m_db);
    q.prepare("UPDATE settings SET value = :val WHERE settingKey = :key");
    q.bindValue(":val", value);
    q.bindValue(":key", settingKey);
    if (!q.exec()) {
        qWarning() << "setSetting failed:" << q.lastError().text();
    }
}

// Generische Methode zum Verschieben in einer prev_item_id-basierten Kette (jetzt optional mit Kategorie-Filter)
void SettingsManager::moveItemInChain(const QString &tableName, int id, bool moveUp, const QString &categoryKey) {
    // 1. Prüfen ob DB offen ist
    if (!m_db.isOpen()) {
        qWarning() << "Datenbank ist nicht geöffnet!";
        return;
    }

    QString queryStr;
    if (tableName == "settings" && !categoryKey.isEmpty()) {
        queryStr = QString(R"(
            WITH RECURSIVE chain(id, prev_item_id) AS (
                SELECT id, prev_item_id FROM settings
                WHERE categoryKey = '%1' AND (prev_item_id IS NULL OR prev_item_id NOT IN (SELECT id FROM settings WHERE categoryKey = '%1'))
                UNION ALL
                SELECT t.id, t.prev_item_id FROM settings t
                JOIN chain c ON t.prev_item_id = c.id
                WHERE t.categoryKey = '%1'
            ) SELECT id FROM chain;
        )").arg(categoryKey);
    } else {
        queryStr = QString(R"(
            WITH RECURSIVE chain(id, prev_item_id) AS (
                SELECT id, prev_item_id FROM %1 WHERE prev_item_id IS NULL
                UNION ALL
                SELECT t.id, t.prev_item_id FROM %1 t JOIN chain c ON t.prev_item_id = c.id
            ) SELECT id FROM chain;
        )").arg(tableName);
    }

    QSqlQuery q(m_db);
    QList<int> ids;
    if (q.exec(queryStr)) {
        while (q.next()) {
            ids.append(q.value(0).toInt());
        }
    } else {
        qWarning() << "moveItemInChain query error:" << q.lastError().text() << "Query was:" << queryStr;
        return;
    }

    qDebug() << "Gefundene IDs in Kette für Kat" << categoryKey << ":" << ids << "Verschiebe ID:" << id << (moveUp ? "UP" : "DOWN");

    int idx = ids.indexOf(id);
    if (idx == -1) {
        qWarning() << "ID" << id << "nicht in der Kette gefunden!";
        return;
    }

    int targetIdx = moveUp ? idx - 1 : idx + 1;
    if (targetIdx < 0 || targetIdx >= ids.size()) {
        qDebug() << "Bereits an der Grenze, kein Verschieben möglich.";
        return;
    }

    int movingId = ids[idx];
    ids.removeAt(idx);
    ids.insert(targetIdx, movingId);

    qDebug() << "Neue Reihenfolge der IDs:" << ids;

    // 2. Schreibe die neue Verkettung nacheinander in die DB
    for (int i = 0; i < ids.size(); ++i) {
        QSqlQuery updateQ(m_db);
        updateQ.prepare(QString("UPDATE %1 SET prev_item_id = :prev WHERE id = :id").arg(tableName));

        if (i == 0) {
            updateQ.bindValue(":prev", QVariant());
        } else {
            updateQ.bindValue(":prev", ids[i - 1]);
        }
        updateQ.bindValue(":id", ids[i]);

        if (!updateQ.exec()) {
            qWarning() << "Chain update failed:" << updateQ.lastError().text();
            return;
        }
    }

    qDebug() << "Verschieben erfolgreich durchgeführt!";
}

void SettingsManager::moveHookUp(int id) {
    // 1. Kategorie des Elements ermitteln, damit nur innerhalb dieser verschoben wird
    QString catKey;
    QSqlQuery q(m_db);
    q.prepare("SELECT categoryKey FROM settings WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        catKey = q.value(0).toString();
    }

    moveItemInChain("settings", id, true, catKey);
}

void SettingsManager::moveHookDown(int id) {
    QString catKey;
    QSqlQuery q(m_db);
    q.prepare("SELECT categoryKey FROM settings WHERE id = :id");
    q.bindValue(":id", id);
    if (q.exec() && q.next()) {
        catKey = q.value(0).toString();
    }

    moveItemInChain("settings", id, false, catKey);
}

void SettingsManager::moveCategoryUp(int id) {
    moveItemInChain("categories", id, true, QString());
}

void SettingsManager::moveCategoryDown(int id) {
    moveItemInChain("categories", id, false, QString());
}

void SettingsManager::saveSetting(const QString &key, const QString &value, const QString &categoryKey, const QString &description, const QString &uiPath, const QString &dataType) {
    // 1. Typschutz gegen Tippfehler (Whitelist)
    QString cleanType = "string";
    QStringList allowedTypes = {"string", "int", "bool", "double", "optionset"};
    if (allowedTypes.contains(dataType)) {
        cleanType = dataType;
    }

    if (!m_db.isOpen()) {
        qWarning() << "Datenbank ist nicht geöffnet!";
        return;
    }

    // Prüfen, ob der Eintrag bereits existiert (Update vs. Insert)
    // Hier vereinfacht als UPSERT oder Prüfung über settingKey/id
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
    q.bindValue(":val", value); // Speichert universell (auch JSON-Strings)
    q.bindValue(":dtype", cleanType);

    if (!q.exec()) {
        qWarning() << "Fehler beim Speichern des Settings:" << q.lastError().text();
    }
}
