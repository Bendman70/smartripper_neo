#pragma once

#include <QObject>
#include <QString>
#include <QHash>

/* ==========================================================================
 * ARCHITEKTUR-DOKUMENTATION & ENTWICKLUNGSLEITFADEN: TRANSLATOR MANAGER
 * ==========================================================================
 *
 * Diese Klasse ist als Vorbereitung für die spätere Internationalisierung (i18n)
 * und Lokalisierung (l10n) der Anwendung konzipiert. Sie bindet nahtlos an die
 * zentrale Settings-Datenbank (SettingsDB) an.
 *
 * 1. DATENQUELLE & ZUGRIFF:
 *    - Der TranslatorManager greift *nur lesend* auf dieselbe SQLite-Datenbank zu,
 *      die auch der SettingsManager verwendet.
 *    - Jeder Text im System bekommt eine eindeutige ID (z.B. "ERR_HDD_WRITE_FULL")
 *      sowie einen Sprachschlüssel (z.B. "de", "en").
 *
 * 2. AUTOMATISIERTER CRAWLER-WORKFLOW (SPÄTERER AUSBAU):
 *    - Um Texte nicht mühsam manuell aus dem Code zu fischen, kann das Qt-Tool
 *      `lupdate` oder ein benutzerdefiniertes Skript genutzt werden, um den Quellcode
 *      nach Textmarkern / IDs zu durchsuchen.
 *
 * 3. LIVE-UMSCHALTUNG ZUR LAUFZEIT (OHNE NEUSTART):
 *    - Wenn der Benutzer im SettingsManager die Sprache ändert, ruft dieser
 *      `setLanguage("en")` auf.
 *    - Der TranslatorManager lädt die neuen Texte aus der SettingsDB ein,
 *      erhöht eine interne Revisionsnummer (`languageVersion`) und feuert das
 *      Signal `languageChanged()`.
 *
 * 4. NUTZUNG IN QML (DER KOMMA-OPERATOR TRICK):
 *    Da QML bei reinen Funktionsaufrufen wie `translator.t("ID")` nicht automatisch
 *    merkt, dass sich der Rückgabewert geändert hat, nutzt man in QML den
 *    Comma-Operator, um die `languageVersion` als Abhängigkeit zu registrieren:
 *
 *    Text {
 *        text: (translator.languageVersion, translator.t("ERR_HDD_WRITE_FULL"))
 *    }
 *
 *    Sobald `languageChanged` feuert, aktualisiert QML die Bindings in Echtzeit!
 * ========================================================================== */

class TranslatorManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(int languageVersion READ languageVersion NOTIFY languageChanged)

public:
    explicit TranslatorManager(QObject *parent = nullptr) : QObject(parent) {}
    virtual ~TranslatorManager() = default;

    // Wird vom SettingsManager aufgerufen, um zur Laufzeit die Sprache zu wechseln
    void setLanguage(const QString &langKey) {
        if (m_currentLang == langKey) return;

        m_currentLang = langKey;

        // TODO (Später): Texte aus der SettingsDB (read-only) in m_dbLookupCache laden

        m_languageVersion++;
        emit languageChanged();
    }

    // Zentrale Übersetzungsfunktion für C++ und QML (via Q_INVOKABLE)
    Q_INVOKABLE QString t(const QString &id) {
        // TODO (Später): Lookup in der DB / Cache. Fallback gibt die ID selbst zurück.
        return m_dbLookupCache.value(id, id);
    }

    int languageVersion() const { return m_languageVersion; }

signals:
    void languageChanged();

private:
    QString m_currentLang = "de";
    int m_languageVersion = 0;
    QHash<QString, QString> m_dbLookupCache;
};