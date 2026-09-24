#include "ChapterModel.h"

ChapterModel::ChapterModel(QObject *parent) : QAbstractListModel(parent) {}

int ChapterModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_chapters.size();
}

QVariant ChapterModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_chapters.size()) return QVariant();

    const auto &item = m_chapters[index.row()];
    switch (role) {
    case ChapterNumberRole: return item.chapterNumber;
    case IsCheckedRole:     return item.isChecked;
    case DurationRole:      return item.duration;
    case TitleTextRole:     return item.titleText.isEmpty() ? QString("Chapter %1").arg(item.chapterNumber) : item.titleText;
    case IsOnlineDataRole:  return item.isOnlineData;
    default:                return QVariant();
    }
}

bool ChapterModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || index.row() >= m_chapters.size()) return false;

    auto &item = m_chapters[index.row()];
    bool changed = false;

    if (role == IsCheckedRole) {
        if (item.isChecked != value.toBool()) {
            item.isChecked = value.toBool();
            changed = true;
        }
    } else if (role == TitleTextRole) {
        if (item.titleText != value.toString()) {
            item.titleText = value.toString();
            changed = true;
        }
    }

    if (changed) {
        emit dataChanged(index, index, {role});
        return true;
    }
    return false;
}

QHash<int, QByteArray> ChapterModel::roleNames() const {
    return {
        {ChapterNumberRole, "chapterNumber"},
        {IsCheckedRole, "isChecked"},
        {DurationRole, "duration"},
        {TitleTextRole, "titleText"},
        {IsOnlineDataRole, "isOnlineData"}
    };
}

void ChapterModel::setChapters(const QVector<ChapterItem> &chapters) {
    beginResetModel();
    m_chapters = chapters;
    endResetModel();
}

void ChapterModel::updateChapterMetadata(int chapterNumber, const QString &newTitle) {
    for (int i = 0; i < m_chapters.size(); ++i) {
        if (m_chapters[i].chapterNumber == chapterNumber) {
            m_chapters[i].titleText = newTitle;
            m_chapters[i].isOnlineData = true;
            QModelIndex idx = index(i, 0);
            emit dataChanged(idx, idx, {TitleTextRole, IsOnlineDataRole});
            break;
        }
    }
}