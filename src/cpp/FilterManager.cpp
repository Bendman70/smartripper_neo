#include "FilterManager.h"
#include <QDebug>

FilterManager::FilterManager(QObject *parent) : QObject(parent) {
}

void FilterManager::setActiveStream(int streamIndex, const QString &streamType) {
    m_activeStreamIndex = streamIndex;
    m_activeStreamType = streamType;
    qDebug() << "FilterManager: Aktiver Stream gesetzt auf Index" << streamIndex << "Typ:" << streamType;
}

void FilterManager::prepareOptions() {
    qDebug() << "FilterManager: Bereite Filteroptionen für Stream" << m_activeStreamIndex << "vor (" << m_activeStreamType << ")";
    // Hier können dynamisch verfügbare Filter geladen werden (z.B. für Video: Resize, Crop, Deinterlace; für Audio: Volume, Equalizer)
}

void FilterManager::addFilter(const QString &filterId) {
    if (m_activeStreamIndex < 0) return;

    m_streamFilters[m_activeStreamIndex].append(filterId);
    qDebug() << "FilterManager: Filter" << filterId << "zu Stream" << m_activeStreamIndex << "hinzugefügt.";
}

void FilterManager::removeFilter(int filterIndex) {
    if (m_activeStreamIndex < 0) return;

    if (m_streamFilters.contains(m_activeStreamIndex)) {
        QStringList &filters = m_streamFilters[m_activeStreamIndex];
        if (filterIndex >= 0 && filterIndex < filters.size()) {
            QString removed = filters.takeAt(filterIndex);
            qDebug() << "FilterManager: Filter" << removed << "von Stream" << m_activeStreamIndex << "entfernt.";
        }
    }
}

QString FilterManager::generateFilterGraphSegment(int streamIndex, const QString &inLabel, const QString &outLabel) const {
    if (!m_streamFilters.contains(streamIndex) || m_streamFilters[streamIndex].isEmpty()) {
        // Wenn keine Filter aktiv sind, einfach durchleiten (Passthrough) oder leer lassen
        if (inLabel.contains(":v:")) {
            return QString("%1copy%2").arg(inLabel, outLabel); // z.B. [0:v:0]copy[v_out]
        } else {
            return QString("%1anull%2").arg(inLabel, outLabel); // z.B. [0:a:0]anull[a_out0]
        }
    }

    const QStringList &filters = m_streamFilters[streamIndex];
    QStringList filterParams;

    // Beispielhafte Zuordnung von Filter-IDs zu FFmpeg-Filterstrings
    for (const QString &fId : filters) {
        if (fId == "scale_720p") {
            filterParams.append("scale=1280:720");
        } else if (fId == "deinterlace") {
            filterParams.append("yadif");
        } else if (fId == "volume_boost") {
            filterParams.append("volume=1.5");
        } else {
            filterParams.append(fId); // Fallback
        }
    }

    QString chain = filterParams.join(",");
    return QString("%1%2%3").arg(inLabel, chain, outLabel);
}