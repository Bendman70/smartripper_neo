#pragma once

#include <QString>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

#include "SettingsManager.h"

struct CodecOption {
    QString id;          // z.B. "libxvid", "libvorbis"
    QString displayName; // z.B. "XVid (MPEG-4 Part 2)"
    QString streamType;  // "VIDEO" oder "AUDIO"
    QStringList presets; // Verfügbare Presets / Qualitätsstufen
};

class CodecManager {
public:
    // Gibt alle verfügbaren Codecs für den jeweiligen Stream-Typ zurück
    static QVector<CodecOption> getAvailableCodecs(const QString &streamType) {
        QVector<CodecOption> codecs;

        if (streamType == "VIDEO") {
            codecs.append({"libx264", "H.264 / AVC", "VIDEO", {"ultrafast", "fast", "medium", "slow"}});
            codecs.append({"libx265", "H.265 / HEVC", "VIDEO", {"fast", "medium", "slow"}});
            codecs.append({"libxvid", "XVid (MPEG-4 Part 2)", "VIDEO", {"High Quality", "Standard", "Fast"}});
            codecs.append({"copy", "Stream Copy", "VIDEO", {}});
        }
        else if (streamType == "AUDIO") {
            codecs.append({"aac", "AAC (Advanced Audio Coding)", "AUDIO", {"128k", "192k", "256k"}});
            codecs.append({"libvorbis", "Ogg Vorbis", "AUDIO", {"Q4 (~128k)", "Q6 (~192k)", "Q8 (~256k)"}});
            codecs.append({"ac3", "AC3 / Dolby Digital", "AUDIO", {"192k", "384k", "448k"}});
            codecs.append({"copy", "Stream Copy", "AUDIO", {}});
        }
        return codecs;
    }

    // Lädt das Profil über das Singleton aus dem SettingsManager
    static QJsonObject loadProfileFromSettings() {
        QString jsonString = SettingsManager::getInstance()->getSetting("dvd_rip", "default_profile").toString();
        if (jsonString.isEmpty()) return QJsonObject();

        QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
        return doc.isObject() ? doc.object() : QJsonObject();
    }

    // Speichert das Profil über das Singleton in den SettingsManager
    static void saveProfileToSettings(const QJsonObject &profileObj) {
        QJsonDocument doc(profileObj);
        QString jsonString = doc.toJson(QJsonDocument::Compact);

        SettingsManager::getInstance()->saveSetting(
            "default_profile",
            jsonString,
            "dvd_rip",
            "Default Rip Profile",
            "dvd/profile",
            "string"
            );
    }
};