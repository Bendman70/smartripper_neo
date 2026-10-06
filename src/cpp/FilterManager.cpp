#include <QRegularExpression>
#include <QProcess>

#include "FilterManager.h"

FilterManager::FilterManager(QObject *parent) : QAbstractListModel(parent) {}

int FilterManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid() || m_activeStreamIndex == -1) return 0;
    return m_streamFilters.value(m_activeStreamIndex).size();
}

QVariant FilterManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || m_activeStreamIndex == -1) return QVariant();

    const auto &filters = m_streamFilters.value(m_activeStreamIndex);
    if (index.row() >= filters.size()) return QVariant();

    auto *filter = filters.at(index.row());
    switch (role) {
    case FilterIdRole:     return filter->filterId();
    case DisplayNameRole:  return filter->displayName();
    case ParametersRole:   return filter->parameters();
    case FilterObjectRole: return QVariant::fromValue(filter);
    default: return QVariant();
    }
}

QHash<int, QByteArray> FilterManager::roleNames() const {
    return {
        {FilterIdRole, "filterId"},
        {DisplayNameRole, "displayName"},
        {ParametersRole, "parameters"},
        {FilterObjectRole, "filterObject"}
    };
}

QVariantList FilterManager::availableFilterOptions() const {
    return m_availableFilterOptions;
}

void FilterManager::setActiveStream(int streamIndex, const QString &streamType) {
    if (m_activeStreamIndex != streamIndex || m_activeStreamType != streamType) {
        beginResetModel();
        m_activeStreamIndex = streamIndex;
        m_activeStreamType = streamType;
        endResetModel();
        prepareOptions();
    }
}

void FilterManager::removeFilter(int filterIndex) {
    if (m_activeStreamIndex == -1) return;

    auto &filters = m_streamFilters[m_activeStreamIndex];
    if (filterIndex >= 0 && filterIndex < filters.size()) {
        beginRemoveRows(QModelIndex(), filterIndex, filterIndex);
        auto *item = filters.takeAt(filterIndex);
        delete item;
        endRemoveRows();
    }
}

void FilterManager::updateFilterParameter(int index, const QString &key, const QVariant &value) {
    if (m_activeStreamIndex == -1) return;

    auto &filters = m_streamFilters[m_activeStreamIndex];
    if (index >= 0 && index < filters.size()) {
        auto params = filters[index]->parameters();
        params[key] = value;
        filters[index]->setParameters(params);
    }
}

QString FilterManager::generateFilterGraphSegment(int streamIndex, const QString &inLabel, const QString &outLabel) const {
    if (!m_streamFilters.contains(streamIndex)) return "";

    QStringList filterParts;
    for (auto *filter : m_streamFilters.value(streamIndex)) {
        // Hier könntest du bei Bedarf auch die Parameter auslesen und anhängen (z.B. scale=1280:720)
        filterParts.append(filter->filterId());
    }

    if (filterParts.isEmpty()) return "";

    return QString("%1%2%3").arg(inLabel, filterParts.join(","), outLabel);
}

void FilterManager::prepareOptions() {
    // Anstatt hardcodierter Listen rufen wir direkt den Parser auf,
    // der die FFmpeg-Filter abruft und nach Video/Audio trennt.
    fetchAvailableFiltersFromFFmpeg();
}

void FilterManager::fetchAvailableFiltersFromFFmpeg() {
    m_availableFilterOptions.clear();

    QProcess process;
    // FFmpeg-Befehl zum Auflisten aller Filter: "ffmpeg -filters"
    process.start("ffmpeg", QStringList() << "-filters");
    if (!process.waitForFinished(3000)) {
        // Fallback, falls ffmpeg nicht erreichbar ist
        return;
    }

    QString output = QString::fromUtf8(process.readAllStandardOutput());
    QStringList lines = output.split('\n');

    // Regulärer Ausdruck zum Parsen der FFmpeg-Ausgabe (z. B. " T.C. scale        V->V   Scale the input video...")
    // Flags: T (Time-varying), S (Slice threaded), C (Chained/Slice...) gefolgt von Filtername, Typ (V->V, A->A, etc.) und Beschreibung
    QRegularExpression rx("^\\s*([T.S<]|[\\. ]){3}\\s+(\\w+)\\s+([AV])->([AV])\\s+(.*)$");

    for (const QString &line : lines) {
        QRegularExpressionMatch match = rx.match(line);
        if (match.hasMatch()) {
            QString filterId = match.captured(2);
            QString inType = match.captured(3);
            QString outType = match.captured(4);
            QString description = match.captured(5).trimmed();

            bool isVideo = (inType == "V" || outType == "V");
            bool isAudio = (inType == "A" || outType == "A");

            // Nur hinzufügen, wenn es zum aktiven Stream-Typ passt
            bool matchesActiveStream = false;
            if (m_activeStreamType.contains("Video", Qt::CaseInsensitive) && isVideo) {
                matchesActiveStream = true;
            } else if (m_activeStreamType.contains("Audio", Qt::CaseInsensitive) && isAudio) {
                matchesActiveStream = true;
            }

            // Wenn kein spezifischer Stream aktiv ist oder er passt, nehmen wir ihn auf
            if (m_activeStreamIndex == -1 || matchesActiveStream) {
                QVariantMap filterInfo;
                filterInfo["id"] = filterId;
                filterInfo["name"] = filterId;
                filterInfo["description"] = description;
                filterInfo["type"] = isVideo ? "video" : "audio";

                m_availableFilterOptions.append(filterInfo);
            }
        }
    }

    emit availableFilterOptionsChanged();
}

void FilterManager::addFilter(const QString &filterId, const QString &displayName) {
    addFilterWithOptions(filterId, displayName, QVariantMap());
}

void FilterManager::addFilterWithOptions(const QString &filterId, const QString &displayName, const QVariantMap &parameters) {
    if (m_activeStreamIndex == -1) return;

    QString name = displayName.isEmpty() ? filterId : displayName;

    beginInsertRows(QModelIndex(), m_streamFilters[m_activeStreamIndex].size(), m_streamFilters[m_activeStreamIndex].size());
    m_streamFilters[m_activeStreamIndex].append(new FilterItem(filterId, name, parameters, this));
    endInsertRows();
}