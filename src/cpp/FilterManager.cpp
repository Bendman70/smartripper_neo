#include "FilterManager.h"
#include <QProcess>
#include <QRegularExpression>

FilterManager::FilterManager(QObject *parent) : QAbstractListModel(parent) {
    prepareOptions();
}

int FilterManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid() || !m_activeStream) return 0;
    return m_activeStream->filters().size();
}

QVariant FilterManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || !m_activeStream) return QVariant();

    const auto &filters = m_activeStream->filters();
    if (index.row() >= filters.size()) return QVariant();

    QVariant var = filters.at(index.row());
    MediaFilterData filterData = var.value<MediaFilterData>();

    switch (role) {
    case FilterNameRole: return filterData.filterName;
    case ArgumentsRole:  return filterData.arguments;
    case EnabledRole:    return filterData.enabled;
    case FilterDataRole: return var;
    default:             return QVariant();
    }
}

QHash<int, QByteArray> FilterManager::roleNames() const {
    return {
        {FilterNameRole, "filterName"},
        {ArgumentsRole, "arguments"},
        {EnabledRole, "enabled"},
        {FilterDataRole, "filterData"}
    };
}

void FilterManager::setActiveStream(MediaStreamData *stream) {
    if (m_activeStream != stream) {
        m_activeStream = stream;
        beginResetModel();
        endResetModel();
    }
}

QVariantList FilterManager::availableFilterOptions() const {
    return m_availableFilterOptions;
}

void FilterManager::addFilter(const QString &filterName, const QString &arguments) {
    if (!m_activeStream) return;

    beginInsertRows(QModelIndex(), m_activeStream->filters().size(), m_activeStream->filters().size());
    m_activeStream->addFilter(filterName, arguments);
    endInsertRows();
}

void FilterManager::removeFilter(int index) {
    if (!m_activeStream) return;

    if (index >= 0 && index < m_activeStream->filters().size()) {
        beginRemoveRows(QModelIndex(), index, index);
        m_activeStream->removeFilter(index);
        endRemoveRows();
    }
}

void FilterManager::updateFilterParameter(int index, const QString &arguments) {
    if (!m_activeStream) return;

    auto filters = m_activeStream->filters();
    if (index >= 0 && index < filters.size()) {
        MediaFilterData f = filters.at(index).value<MediaFilterData>();
        f.arguments = arguments;
        m_activeStream->removeFilter(index);
    }
}

void FilterManager::prepareOptions() {
    fetchAvailableFiltersFromFFmpeg();
}

void FilterManager::fetchAvailableFiltersFromFFmpeg() {
    m_availableFilterOptions.clear();

    QProcess process;
    process.start("ffmpeg", QStringList() << "-filters");
    if (!process.waitForFinished(3000)) {
        return;
    }

    QString output = QString::fromUtf8(process.readAllStandardOutput());
    QStringList lines = output.split('\n');

    QRegularExpression rx("^\\s*([T.S<]|[\\. ]){3}\\s+(\\w+)\\s+([AV])->([AV])\\s+(.*)$");

    for (const QString &line : lines) {
        QRegularExpressionMatch match = rx.match(line);
        if (match.hasMatch()) {
            QString filterId = match.captured(2);
            QString inType = match.captured(3);
            QString outType = match.captured(4);
            QString description = match.captured(5).trimmed();

            QVariantMap filterInfo;
            filterInfo["id"] = filterId;
            filterInfo["name"] = filterId;
            filterInfo["description"] = description;
            filterInfo["type"] = (inType == "V" || outType == "V") ? "video" : "audio";

            m_availableFilterOptions.append(filterInfo);
        }
    }

    emit availableFilterOptionsChanged();
}