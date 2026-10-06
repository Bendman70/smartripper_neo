#include "TreeManager.h"
#include "MediaJobManager.h"

TreeManager::TreeManager(QObject *parent) : QAbstractListModel(parent) {}

int TreeManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_nodes.size();
}

QVariant TreeManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_nodes.size()) return QVariant();

    auto node = m_nodes.at(index.row());
    if (!node) return QVariant();

    switch (role) {
    case Qt::UserRole + 1: return node->titleIndex();
    case Qt::UserRole + 2: return node->angleCount();
    case Qt::UserRole + 3: return node->titleName();
    case Qt::UserRole + 4: return node->duration();
    case Qt::UserRole + 5: return node->displayText();
    case Qt::UserRole + 6: return node->indent();
    case Qt::UserRole + 7: return node->hasChildren();
    case Qt::UserRole + 8: return node->isExpanded();
    case Qt::UserRole + 9: return node->isSelected();
    case Qt::UserRole + 10: return node->isBold();
    case Qt::UserRole + 11: return QVariant::fromValue(node);
    default: return node->titleName();
    }
}

QHash<int, QByteArray> TreeManager::roleNames() const {
    return {
        {Qt::UserRole + 1, "titleIndex"},
        {Qt::UserRole + 2, "angleCount"},
        {Qt::UserRole + 3, "titleName"},
        {Qt::UserRole + 4, "duration"},
        {Qt::UserRole + 5, "displayText"},
        {Qt::UserRole + 6, "indent"},
        {Qt::UserRole + 7, "hasChildren"},
        {Qt::UserRole + 8, "isExpanded"},
        {Qt::UserRole + 9, "isSelected"},
        {Qt::UserRole + 10, "isBold"},
        {Qt::UserRole + 11, "nodeObject"}
    };
}

bool TreeManager::openAndParseDvd(const QString &devicePath) {
    if (!DvdReader::instance().openAndParseDvd(devicePath)) {
        m_dvdTitle = "Fehler beim Lesen der DVD";
        emit dvdTitleChanged();
        return false;
    }

    m_dvdTitle = DvdReader::instance().getDvdTitle();
    emit dvdTitleChanged();
    return true;
}

void TreeManager::rebuildFromJobManager() {
    beginResetModel();
    qDeleteAll(m_nodes);
    m_nodes.clear();

    auto &jobMgr = MediaJobManager::instance();
    const auto &discs = jobMgr.discs();

    int discIndex = 1;
    for (auto *obj : discs) {
        auto *disc = qobject_cast<MediaDisc*>(obj);
        if (!disc) continue;

        // Disc-Kopfzeile als Node hinzufügen (als Header markiert)
        QString discHeaderText = QString("Disc %1: %2").arg(discIndex++).arg(disc->discName());
        auto *headerNode = new TitleNode(0, disc->jobs().size(), "", discHeaderText, this);
        headerNode->setIsHeader(true);
        m_nodes.append(headerNode);

        // Jobs der Disc durchgehen
        for (const auto *job : disc->jobs()) {
            if (!job) continue;
            QString titleText = QString("%1 [%2]").arg(job->title()).arg(job->duration());
            // TitleNode(int titleIndex, int angleCount, QString duration, QString titleName, QObject *parent)
            m_nodes.append(new TitleNode(0, 1, job->duration(), titleText, this));
        }
    }

    endResetModel();
}

void TreeManager::clearTree() {
    beginResetModel();
    qDeleteAll(m_nodes);
    m_nodes.clear();
    endResetModel();
}

void TreeManager::addTitleAsJob(int titleIndex, int angleIndex) {
    MediaJobManager::instance().addJob(titleIndex, 1, angleIndex, QString("Titel %1").arg(titleIndex));
}

void TreeManager::toggleNode(int index) {
    if (index >= 0 && index < m_nodes.size()) {
        auto *node = m_nodes.at(index);
        if (node) {
            node->setExpanded(!node->isExpanded());
            emit dataChanged(createIndex(index, 0), createIndex(index, 0), {Qt::UserRole + 8});
        }
    }
}

void TreeManager::setSelectedNode(int index) {
    if (index >= 0 && index < m_nodes.size()) {
        // Alle anderen Knoten auf unselektiert setzen
        for (int i = 0; i < m_nodes.size(); ++i) {
            if (m_nodes.at(i)) {
                m_nodes.at(i)->setIsSelected(i == index);
            }
        }
        emit dataChanged(createIndex(0, 0), createIndex(m_nodes.size() - 1, 0), {Qt::UserRole + 9});
    }
}