#include "StreamFilterManager.h"
#include <QDebug>

StreamFilterManager::StreamFilterManager(QObject *parent) : QObject(parent) {}

QVariantList StreamFilterManager::activeFilterModel() const {
    QVariantList list;
    for (const auto &item : m_currentActiveFilters) {
        QVariantMap map;
        map["filterId"] = item.filterId;
        map["filterName"] = item.filterName;
        map["streamType"] = item.streamType;
        map["filterConfigSummary"] = item.filterConfigSummary;
        list.append(map);
    }
    return list;
}

QVariantList StreamFilterManager::availableFilterOptions() const {
    QVariantList list;
    for (const auto &opt : m_currentAvailableOptions) {
        QVariantMap map;
        map["filterId"] = opt.filterId;
        map["filterDisplayName"] = opt.filterDisplayName;
        list.append(map);
    }
    return list;
}

void StreamFilterManager::setActiveStream(int streamIndex, const QString &streamType) {
    m_activeStreamIndex = streamIndex;
    m_activeStreamType = streamType;
    refreshActiveFilterView();
}

void StreamFilterManager::prepareOptions() {
    m_currentAvailableOptions.clear();

    if (m_activeStreamType == "VIDEO") {
        // --- FFmpeg Video Filter ---
        m_currentAvailableOptions.append(FilterOptionItem{"deinterlace", "Deinterlace (Yadif)"});
        m_currentAvailableOptions.append(FilterOptionItem{"scale", "Skalieren (Scale)"});
        m_currentAvailableOptions.append(FilterOptionItem{"crop", "Zuschneiden (Crop)"});
        m_currentAvailableOptions.append(FilterOptionItem{"denoise", "Rauschunterdrückung (HQDN3D)"});
        m_currentAvailableOptions.append(FilterOptionItem{"sharpen", "Schärfen (Unsharp)"});
    }
    else if (m_activeStreamType == "AUDIO") {
        // --- FFmpeg Audio Filter ---
        m_currentAvailableOptions.append(FilterOptionItem{"normalize", "Normalisieren (Loudnorm)"});
        m_currentAvailableOptions.append(FilterOptionItem{"volume", "Lautstärke anpassen"});
        m_currentAvailableOptions.append(FilterOptionItem{"downmix", "Stereo Downmix"});
    }
    else if (m_activeStreamType == "SUB") {
        // --- Untertitel Filter ---
        bool hasSubFilter = false;
        if (m_streamFilters.contains(m_activeStreamIndex)) {
            for (const auto &f : m_streamFilters[m_activeStreamIndex]) {
                if (f.filterId == "forced_only") {
                    hasSubFilter = true;
                    break;
                }
            }
        }
        if (!hasSubFilter) {
            m_currentAvailableOptions.append(FilterOptionItem{"forced_only", "Nur erzwungene Untertitel (Forced Only)"});
        }
    }

    emit availableFilterOptionsChanged();
}

void StreamFilterManager::addFilter(const QString &filterId) {
    if (m_activeStreamIndex < 0) return;

    QString displayName;
    QString summary = "Standard";

    // FFmpeg Video Filter Mapping
    if (filterId == "deinterlace") { displayName = "Deinterlace (Yadif)"; summary = "yadif=0"; }
    else if (filterId == "scale") { displayName = "Scale"; summary = "scale=720:576"; }
    else if (filterId == "crop") { displayName = "Crop"; summary = "crop=iw:ih:0:0"; }
    else if (filterId == "denoise") { displayName = "Denoise (HQDN3D)"; summary = "hqdn3d=4.0:3.0:6.0:4.5"; }
    else if (filterId == "sharpen") { displayName = "Sharpen (Unsharp)"; summary = "unsharp=5:5:1.0"; }

    // FFmpeg Audio Filter Mapping
    else if (filterId == "normalize") { displayName = "Normalizer (Loudnorm)"; summary = "loudnorm=I=-23:TP=-2:LRA=11"; }
    else if (filterId == "volume") { displayName = "Volume"; summary = "volume=1.0"; }
    else if (filterId == "downmix") { displayName = "Stereo Downmix"; summary = "pan=stereo|c0=c0|c1=c1"; }

    // Untertitel
    else if (filterId == "forced_only") { displayName = "Forced Subs Only"; summary = "aktiviert"; }
    else { displayName = "Filter"; }

    FilterItem newItem{filterId, displayName, m_activeStreamType, summary};

    m_streamFilters[m_activeStreamIndex].append(newItem);
    refreshActiveFilterView();
}

void StreamFilterManager::removeFilter(int filterIndex) {
    if (m_activeStreamIndex < 0) return;
    if (!m_streamFilters.contains(m_activeStreamIndex)) return;

    auto &list = m_streamFilters[m_activeStreamIndex];
    if (filterIndex >= 0 && filterIndex < list.size()) {
        list.removeAt(filterIndex);
        refreshActiveFilterView();
    }
}

void StreamFilterManager::refreshActiveFilterView() {
    m_currentActiveFilters.clear();
    if (m_activeStreamIndex >= 0 && m_streamFilters.contains(m_activeStreamIndex)) {
        m_currentActiveFilters = m_streamFilters[m_activeStreamIndex];
    }
    emit activeFilterModelChanged();
}

void StreamFilterManager::clearAll() {
    m_streamFilters.clear();
    m_activeStreamIndex = -1;
    m_activeStreamType.clear();
    m_currentActiveFilters.clear();
    m_currentAvailableOptions.clear();
    emit activeFilterModelChanged();
    emit availableFilterOptionsChanged();
}

QString StreamFilterManager::generateFfmpegFilterString(int streamIndex) const {
    if (!m_streamFilters.contains(streamIndex)) return QString();

    QStringList filterParts;

    for (const auto &item : m_streamFilters[streamIndex]) {
        // Hier dient die 'filterId' als eindeutiger technischer Schlüssel!
        if (item.filterId == "deinterlace") {
            filterParts.append("yadif=0");
        }
        else if (item.filterId == "scale") {
            // Optional: Hier könnten später auch echte UI-Parameter übergeben werden
            filterParts.append("scale=720:576");
        }
        else if (item.filterId == "crop") {
            filterParts.append("crop=iw:ih:0:0");
        }
        else if (item.filterId == "denoise") {
            filterParts.append("hqdn3d=4.0:3.0:6.0:4.5");
        }
        else if (item.filterId == "normalize") {
            filterParts.append("loudnorm=I=-23:TP=-2:LRA=11");
        }
        else if (item.filterId == "volume") {
            filterParts.append("volume=1.0");
        }
        else if (item.filterId == "downmix") {
            filterParts.append("pan=stereo|c0=c0|c1=c1");
        }
        // "forced_only" ist z.B. kein FFmpeg-Filtergraph-Befehl,
        // sondern steuert später das DVD-Demuxing / Subtitle-Flagging
    }

    // FFmpeg verkettet Filter innerhalb einer Kette mit Kommas
    return filterParts.join(",");
}

QString StreamFilterManager::generateFilterGraphSegment(int streamIndex, const QString &inputLabel, const QString &outputLabel) const {
    if (!m_streamFilters.contains(streamIndex) || m_streamFilters[streamIndex].isEmpty()) {
        // Keine Filter gesetzt? Trotzdem durchleiten (Passthrough: [in]copy[out] oder direkt verbinden)
        return QString("%1 copy %2").arg(inputLabel, outputLabel);
    }

    QStringList filterCommands;
    for (const auto &item : m_streamFilters[streamIndex]) {
        if (item.filterId == "deinterlace") filterCommands.append("yadif=0");
        else if (item.filterId == "scale") filterCommands.append("scale=720:576");
        else if (item.filterId == "crop") filterCommands.append("crop=iw:ih:0:0");
        else if (item.filterId == "denoise") filterCommands.append("hqdn3d=4.0:3.0:6.0:4.5");
        else if (item.filterId == "normalize") filterCommands.append("loudnorm=I=-23:TP=-2:LRA=11");
        else if (item.filterId == "volume") filterCommands.append("volume=1.0");
        else if (item.filterId == "downmix") filterCommands.append("pan=stereo|c0=c0|c1=c1");
    }

    if (filterCommands.isEmpty()) {
        return QString("%1 copy %2").arg(inputLabel, outputLabel);
    }

    // Beispiel-Ergebnis für den Graph:
    // [0:v:0]yadif=0,scale=720:576[v_out0]
    QString chainedFilters = filterCommands.join(",");
    return QString("%1%2%3").arg(inputLabel, chainedFilters, outputLabel);
}