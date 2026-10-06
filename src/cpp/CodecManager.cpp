#include "CodecManager.h"
#include <QProcess>

CodecManager::CodecManager(QObject *parent) : QObject(parent) {
    // Standardmäßig Video-Codecs laden
    loadCodecsForStreamType("VIDEO");
}

QVariantList CodecManager::availableCodecs() const {
    return m_availableCodecs;
}

void CodecManager::loadCodecsForStreamType(const QString &streamType) {
    if (m_currentStreamType == streamType && !m_availableCodecs.isEmpty()) return;

    m_currentStreamType = streamType.toUpper();
    m_availableCodecs.clear();

    if (m_currentStreamType == "VIDEO") {
        m_availableCodecs.append(QVariantMap{
            {"id", "libx264"},
            {"displayName", "H.264 / AVC"},
            {"presets", QStringList{"ultrafast", "superfast", "veryfast", "faster", "fast", "medium", "slow", "slower", "veryslow"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "libx265"},
            {"displayName", "H.265 / HEVC"},
            {"presets", QStringList{"fast", "medium", "slow"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "libxvid"},
            {"displayName", "XVid (MPEG-4 Part 2)"},
            {"presets", QStringList{"High Quality", "Standard", "Fast"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "copy"},
            {"displayName", "Stream Copy (Ohne Neuberechnung)"},
            {"presets", QStringList{}}
        });
    } else if (m_currentStreamType == "AUDIO") {
        m_availableCodecs.append(QVariantMap{
            {"id", "aac"},
            {"displayName", "AAC (Advanced Audio Coding)"},
            {"presets", QStringList{"128k", "192k", "256k", "320k"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "libvorbis"},
            {"displayName", "Ogg Vorbis"},
            {"presets", QStringList{"Q4 (~128k)", "Q6 (~192k)", "Q8 (~256k)"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "ac3"},
            {"displayName", "AC3 / Dolby Digital"},
            {"presets", QStringList{"192k", "384k", "448k"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "copy"},
            {"displayName", "Stream Copy (Ohne Neuberechnung)"},
            {"presets", QStringList{}}
        });
    }

    emit availableCodecsChanged();
}

QVariantMap CodecManager::getCodecDetails(const QString &codecId) const {
    for (const QVariant &item : m_availableCodecs) {
        QVariantMap map = item.toMap();
        if (map.value("id").toString() == codecId) {
            return map;
        }
    }
    return QVariantMap();
}

QJsonObject CodecManager::loadProfileFromSettings() const {
    QVariant settingVal = SettingsManager::instance()->getSetting("dvd_rip", "default_profile");
    QString jsonString = settingVal.toString();
    if (jsonString.isEmpty()) return QJsonObject();

    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    return doc.isObject() ? doc.object() : QJsonObject();
}

void CodecManager::saveProfileToSettings(const QJsonObject &profileObj) const {
    QJsonDocument doc(profileObj);
    QString jsonString = doc.toJson(QJsonDocument::Compact);

    SettingsManager::instance()->saveSetting(
        "default_profile",
        jsonString,
        "dvd_rip",
        "Default Rip Profile",
        "dvd/profile",
        "string"
        );
}