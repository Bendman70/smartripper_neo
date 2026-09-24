#include "CombinedStreamModel.h"

CombinedStreamModel::CombinedStreamModel(QObject *parent) : QAbstractListModel(parent) {}

QHash<int, QByteArray> CombinedStreamModel::roleNames() const {
    QHash<int, QByteArray> roles;
    roles[IsCheckedRole] = "isChecked";
    roles[StreamTypeRole] = "streamType";
    roles[StreamIdRole] = "streamId";
    roles[LangNameRole] = "langName";
    roles[Details1Role] = "details1";
    roles[Details2Role] = "details2";
    roles[Details3Role] = "details3";
    roles[IsSelectedRole] = "isSelected";
    roles[OriginalIndexRole] = "originalIndex";
    return roles;
}

int CombinedStreamModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_streams.size();
}

QVariant CombinedStreamModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_streams.size()) return QVariant();

    const auto &item = m_streams[index.row()];
    switch (role) {
    case IsCheckedRole:    return item.isChecked;
    case StreamTypeRole:   return item.streamType;
    case StreamIdRole:     return item.streamId;
    case LangNameRole:     return item.langName;
    case Details1Role:     return item.details1;
    case Details2Role:     return item.details2;
    case Details3Role:     return item.details3;
    case IsSelectedRole:   return item.isSelected;
    case OriginalIndexRole:return item.originalIndex;
    default:               return QVariant();
    }
}

bool CombinedStreamModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || index.row() >= m_streams.size()) return false;

    auto &item = m_streams[index.row()];
    if (role == IsCheckedRole) {
        item.isChecked = value.toBool();
        emit dataChanged(index, index, {IsCheckedRole});
        return true;
    }
    return false;
}

Qt::ItemFlags CombinedStreamModel::flags(const QModelIndex &index) const {
    if (!index.isValid()) return Qt::NoItemFlags;
    return Qt::ItemIsEditable | QAbstractListModel::flags(index);
}

void CombinedStreamModel::setStreams(const QVector<CombinedStreamItem> &streams) {
    beginResetModel();
    m_streams = streams;
    endResetModel();
}

QVector<CombinedStreamItem> CombinedStreamModel::streams() const {
    return m_streams;
}

void CombinedStreamModel::selectStream(int index) {
    if (index < 0 || index >= m_streams.size()) return;

    int oldSelectedIndex = -1;
    for (int i = 0; i < m_streams.size(); ++i) {
        if (m_streams[i].isSelected) oldSelectedIndex = i;
        m_streams[i].isSelected = (i == index);
    }

    if (oldSelectedIndex != -1) {
        emit dataChanged(createIndex(oldSelectedIndex, 0), createIndex(oldSelectedIndex, 0), {IsSelectedRole});
    }
    emit dataChanged(createIndex(index, 0), createIndex(index, 0), {IsSelectedRole});
}

CombinedStreamItem CombinedStreamModel::getItem(int index) const {
    if (index < 0 || index >= m_streams.size()) return CombinedStreamItem{};
    return m_streams[index];
}