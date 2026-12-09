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
    const QString normalizedType = streamType.trimmed().toUpper();
    if (m_currentStreamType == normalizedType && !m_availableCodecs.isEmpty()) return;

    m_currentStreamType = normalizedType;
    m_availableCodecs.clear();

    if (m_currentStreamType == "VIDEO") {
        m_availableCodecs.append(QVariantMap{
            {"id", "libx264"},
            {"codecId", "libx264"},
            {"name", "H.264 / AVC"},
            {"displayName", "H.264 / AVC"},
            {"presets", QStringList{"ultrafast", "superfast", "veryfast", "faster", "fast", "medium", "slow", "slower", "veryslow"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "libx265"},
            {"codecId", "libx265"},
            {"name", "H.265 / HEVC"},
            {"displayName", "H.265 / HEVC"},
            {"presets", QStringList{"fast", "medium", "slow"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "libxvid"},
            {"codecId", "libxvid"},
            {"name", "XVid (MPEG-4 Part 2)"},
            {"displayName", "XVid (MPEG-4 Part 2)"},
            {"presets", QStringList{"High Quality", "Standard", "Fast"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "copy"},
            {"codecId", "copy"},
            {"name", "Stream Copy (Ohne Neuberechnung)"},
            {"displayName", "Stream Copy (Ohne Neuberechnung)"},
            {"presets", QStringList{}}
        });
    } else if (m_currentStreamType == "AUDIO") {
        m_availableCodecs.append(QVariantMap{
            {"id", "aac"},
            {"codecId", "aac"},
            {"name", "AAC (Advanced Audio Coding)"},
            {"displayName", "AAC (Advanced Audio Coding)"},
            {"presets", QStringList{"128k", "192k", "256k", "320k"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "libvorbis"},
            {"codecId", "libvorbis"},
            {"name", "Ogg Vorbis"},
            {"displayName", "Ogg Vorbis"},
            {"presets", QStringList{"Q4 (~128k)", "Q6 (~192k)", "Q8 (~256k)"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "ac3"},
            {"codecId", "ac3"},
            {"name", "AC3 / Dolby Digital"},
            {"displayName", "AC3 / Dolby Digital"},
            {"presets", QStringList{"192k", "384k", "448k"}}
        });
        m_availableCodecs.append(QVariantMap{
            {"id", "copy"},
            {"codecId", "copy"},
            {"name", "Stream Copy (Ohne Neuberechnung)"},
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