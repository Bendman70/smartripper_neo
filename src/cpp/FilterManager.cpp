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
    if (index.row() < 0 || index.row() >= filters.size()) return QVariant();

    QVariant var = filters.at(index.row());
    MediaFilterData filterData = var.value<MediaFilterData>();

    switch (role) {
    case FilterNameRole: return filterData.filterName;
    case ArgumentsRole:  return filterData.arguments;
    case EnabledRole:    return filterData.enabled;
    case FilterDataRole: return var;
    case FilterConfigSummaryRole:
        return filterData.arguments.isEmpty()
                   ? filterData.filterName
                   : QStringLiteral("%1 (%2)").arg(filterData.filterName, filterData.arguments);
    default:             return QVariant();
    }
}

QHash<int, QByteArray> FilterManager::roleNames() const {
    return {
        {FilterNameRole, "filterName"},
        {ArgumentsRole, "arguments"},
        {EnabledRole, "enabled"},
        {FilterDataRole, "filterData"},
        {FilterConfigSummaryRole, "filterConfigSummary"}
    };
}

void FilterManager::setActiveStream(MediaStreamData *stream) {
    if (m_activeStream != stream) {
        beginResetModel();
        m_activeStream = stream;
        m_selectedFilterIndex = -1;
        endResetModel();
        emit selectedFilterIndexChanged();
    }
}

QVariantList FilterManager::availableFilterOptions() const {
    return m_availableFilterOptions;
}

void FilterManager::setSelectedFilterIndex(int index) {
    const int count = m_activeStream ? m_activeStream->filters().size() : 0;
    const int bounded = (index >= 0 && index < count) ? index : -1;
    if (m_selectedFilterIndex != bounded) {
        m_selectedFilterIndex = bounded;
        emit selectedFilterIndexChanged();
    }
}

void FilterManager::addFilter(const QString &filterName, const QString &arguments) {
    if (!m_activeStream || filterName.trimmed().isEmpty()) return;

    const int newRow = m_activeStream->filters().size();
    beginInsertRows(QModelIndex(), newRow, newRow);
    m_activeStream->addFilter(filterName, arguments);
    endInsertRows();

    setSelectedFilterIndex(newRow);
}

void FilterManager::removeFilter(int index) {
    if (!m_activeStream) return;

    if (index >= 0 && index < m_activeStream->filters().size()) {
        beginRemoveRows(QModelIndex(), index, index);
        m_activeStream->removeFilter(index);
        endRemoveRows();

        const int count = m_activeStream->filters().size();
        if (count == 0) {
            setSelectedFilterIndex(-1);
        } else if (m_selectedFilterIndex >= count) {
            setSelectedFilterIndex(count - 1);
        } else if (m_selectedFilterIndex == index) {
            setSelectedFilterIndex(qMin(index, count - 1));
        }
    }
}

void FilterManager::updateFilterParameter(int index, const QString &arguments) {
    if (!m_activeStream) return;

    QVariantList filters = m_activeStream->filters();
    if (index >= 0 && index < filters.size()) {
        MediaFilterData filterData = filters.at(index).value<MediaFilterData>();
        if (filterData.arguments == arguments) {
            return;
        }
        filterData.arguments = arguments;
        filters[index] = QVariant::fromValue(filterData);
        m_activeStream->setFilters(filters);
        const QModelIndex modelIndex = this->index(index, 0);
        emit dataChanged(modelIndex, modelIndex, {ArgumentsRole, FilterDataRole, FilterConfigSummaryRole});
    }
}

void FilterManager::prepareOptions() {
    fetchAvailableFiltersFromFFmpeg();
}

void FilterManager::fetchAvailableFiltersFromFFmpeg() {
    m_availableFilterOptions.clear();

    QProcess process;
    process.start(QStringLiteral("ffmpeg"), QStringList() << QStringLiteral("-filters"));
    if (process.waitForFinished(3000)) {
        const QString output = QString::fromUtf8(process.readAllStandardOutput());
        const QStringList lines = output.split('\n');

        QRegularExpression rx(QStringLiteral("^\\s*([T.S<]|[\\. ]){3}\\s+(\\w+)\\s+([AV])->([AV])\\s+(.*)$"));

        for (const QString &line : lines) {
            QRegularExpressionMatch match = rx.match(line);
            if (match.hasMatch()) {
                const QString filterId = match.captured(2);
                const QString inType = match.captured(3);
                const QString outType = match.captured(4);
                const QString description = match.captured(5).trimmed();

                QVariantMap filterInfo;
                filterInfo[QStringLiteral("id")] = filterId;
                filterInfo[QStringLiteral("filterId")] = filterId;
                filterInfo[QStringLiteral("name")] = filterId;
                filterInfo[QStringLiteral("displayName")] = filterId;
                filterInfo[QStringLiteral("filterDisplayName")] = filterId;
                filterInfo[QStringLiteral("description")] = description;
                filterInfo[QStringLiteral("type")] = (inType == QLatin1String("V") || outType == QLatin1String("V")) ? QStringLiteral("video") : QStringLiteral("audio");

                m_availableFilterOptions.append(filterInfo);
            }
        }
    }

    emit availableFilterOptionsChanged();
}