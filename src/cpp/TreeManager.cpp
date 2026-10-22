#include "TreeManager.h"
#include "MediaJobManager.h"
#include "MediaDisc.h"
#include <QDebug>
#include <algorithm>

TreeManager::TreeManager(QObject *parent)
    : QAbstractListModel(parent), m_dvdTitle(tr("Keine DVD geladen")) {}

int TreeManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_nodes.size();
}

QVariant TreeManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_nodes.size()) return QVariant();

    auto node = m_nodes.at(index.row());
    if (!node) return QVariant();

    switch (role) {
    case TitleIndexRole:  return node->titleIndex();
    case AngleCountRole:  return node->angleCount();
    case TitleNameRole:   return node->titleName();
    case DurationRole:    return node->duration();
    case NodeObjectRole:  return QVariant::fromValue(node);
    case IndentRole:      return node->indent();
    case HasChildrenRole: return node->hasChildren();
    case IsExpandedRole:  return node->isExpanded();
    case IsSelectedRole:  return node->isSelected();
    case IsBoldRole:      return node->isBold();
    case PgcIndexRole:    return node->pgcIndex();
    case IsVisibleRole:   return node->isVisible();
    case IsEnabledRole: {
        if (node->indent() == 0) return true; // Header sind immer aktiv

        // Prüfen, ob der Job im MediaJobManager als exportiert markiert ist
        auto &jobMgr = MediaJobManager::instance();
        for (auto *disc : jobMgr.discs()) {
            if (disc) {
                for (const auto &job : disc->jobs()) {
                    if (job.titleIndex == node->titleIndex() && job.chainIndex == node->pgcIndex()) {
                        return job.exportedToTs;
                    }
                }
            }
        }
        return false;
    }
    default: return node->titleName();
    }
}

bool TreeManager::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || index.row() >= m_nodes.size()) return false;

    auto node = m_nodes.at(index.row());
    if (!node) return false;

    if (role == IsSelectedRole) {
        // Nicht-exportierte/deaktivierte Knoten dürfen nicht selektiert werden können
        QVariant enabledVal = data(index, IsEnabledRole);
        if (!enabledVal.isValid() || !enabledVal.toBool()) {
            return false;
        }

        bool newState = value.toBool();

        // SINGLE-SELECT: Wenn ein Knoten ausgewählt wird, alle anderen Jobs/PGCs im linken Baum abwählen!
        if (newState) {
            for (int i = 0; i < m_nodes.size(); ++i) {
                if (m_nodes.at(i) && m_nodes.at(i)->indent() > 0) {
                    bool wasSelected = m_nodes.at(i)->isSelected();
                    bool shouldBeSelected = (i == index.row());
                    m_nodes.at(i)->setIsSelected(shouldBeSelected);
                    if (wasSelected != shouldBeSelected) {
                        emit dataChanged(createIndex(i, 0), createIndex(i, 0), {IsSelectedRole});
                    }
                }
            }
        } else {
            node->setIsSelected(false);
            emit dataChanged(index, index, {IsSelectedRole});
        }

        // An den JobManager propagieren
        if (node->indent() > 0) {
            int discNumber = 1;
            for (int i = index.row(); i >= 0; --i) {
                if (m_nodes.at(i)->indent() == 0) {
                    discNumber = m_nodes.at(i)->titleIndex();
                    break;
                }
            }
            MediaJobManager::instance().setRipJobSelected(discNumber, node->titleIndex(), node->pgcIndex(), node->isSelected());
        }

        return true;
    }

    return false;
}

Qt::ItemFlags TreeManager::flags(const QModelIndex &index) const {
    if (!index.isValid()) return Qt::NoItemFlags;
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

QHash<int, QByteArray> TreeManager::roleNames() const {
    return {
        {TitleIndexRole, "titleIndex"},
        {AngleCountRole, "angleCount"},
        {TitleNameRole, "titleName"},
        {DurationRole, "duration"},
        {NodeObjectRole, "nodeObject"},
        {IndentRole, "indent"},
        {HasChildrenRole, "hasChildren"},
        {IsExpandedRole, "isExpanded"},
        {IsSelectedRole, "isSelected"},
        {IsBoldRole, "isBold"},
        {PgcIndexRole, "pgcIndex"},
        {IsVisibleRole, "isVisible"},
        {IsEnabledRole, "isEnabled"}
    };
}

void TreeManager::rebuildFromJobManager() {
    beginResetModel();
    qDeleteAll(m_nodes);
    m_nodes.clear();

    auto &jobMgr = MediaJobManager::instance();
    const auto &discs = jobMgr.discs();

    QList<MediaDisc*> sortedDiscs;
    for (auto *obj : discs) {
        auto *disc = qobject_cast<MediaDisc*>(obj);
        if (disc) sortedDiscs.append(disc);
    }

    std::sort(sortedDiscs.begin(), sortedDiscs.end(), [](MediaDisc* a, MediaDisc* b) {
        return a->discIndex() < b->discIndex();
    });

    bool firstExportedFound = false;

    for (auto *disc : sortedDiscs) {
        QString dvdTitle = disc->discTitle().trimmed();
        if (dvdTitle.isEmpty() && disc->driveManager()) {
            dvdTitle = disc->driveManager()->dvdTitle().trimmed();
        }
        if (dvdTitle.isEmpty()) dvdTitle = jobMgr.dvdName().trimmed();
        if (dvdTitle.isEmpty()) dvdTitle = tr("Unbenannte Disc");

        QString discHeaderText = QString("Disc %1: %2").arg(disc->discIndex()).arg(dvdTitle);
        discHeaderText.remove('[');
        discHeaderText.remove(']');

        // Wir prüfen vorab, ob diese Disc überhaupt exportierte Jobs besitzt
        QVector<RipJobItem> validJobs;
        for (const auto &job : disc->jobs()) {
            if (job.exportedToTs) {
                validJobs.append(job);
            }
        }

        auto *discNode = new TitleNode(disc->discIndex(), 0, validJobs.size(), "", discHeaderText, this);
        discNode->setIsHeader(true);
        discNode->setExpanded(true);
        discNode->setIndent(0);
        discNode->setHasChildren(validJobs.size() > 0);
        m_nodes.append(discNode);

        for (const auto &job : validJobs) {
            QString titleNameStr = !job.titleName.isEmpty() ? job.titleName : QString("Titel %1 -> Chain %2").arg(job.titleIndex).arg(job.chainIndex);
            QString itemText = titleNameStr;
            itemText.remove('[');
            itemText.remove(']');

            auto *jobNode = new TitleNode(job.titleIndex, job.chainIndex, job.angleIndex, job.titleName, itemText, this);
            jobNode->setIndent(1);
            jobNode->setIsVisible(true);

            // Automatisch NUR den ALLERERSTEN tatsächlich exportierten PGC selektieren
            bool shouldSelect = false;
            if (job.exportedToTs && !firstExportedFound) {
                shouldSelect = true;
                firstExportedFound = true;
            }
            jobNode->setIsSelected(shouldSelect);

            m_nodes.append(jobNode);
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
    Q_UNUSED(angleIndex);
    qDebug() << qPrintable(tr("[TreeManager] addTitleAsJob aufgerufen für Titel-Index: %1").arg(titleIndex));
}

void TreeManager::toggleNode(int index) {
    if (index >= 0 && index < m_nodes.size()) {
        auto *node = m_nodes.at(index);

        if (node && node->hasChildren()) {
            bool isNowExpanded = !node->isExpanded();
            node->setExpanded(isNowExpanded);
            emit dataChanged(createIndex(index, 0), createIndex(index, 0), {IsExpandedRole});

            int childIndex = index + 1;
            while (childIndex < m_nodes.size() && m_nodes.at(childIndex)->indent() > 0) {
                m_nodes.at(childIndex)->setIsVisible(isNowExpanded);
                childIndex++;
            }

            if (childIndex > index + 1) {
                emit dataChanged(createIndex(index + 1, 0), createIndex(childIndex - 1, 0), {IsVisibleRole});
            }
        }
    }
}

void TreeManager::setSelectedNode(int index) {
    if (index >= 0 && index < m_nodes.size()) {
        auto *node = m_nodes.at(index);
        if (node && !node->isBold() && node->indent() > 0) {
            setNodeChecked(index, true);
        }
    }
}

void TreeManager::setNodeChecked(int index, bool checked) {
    if (index >= 0 && index < m_nodes.size()) {
        QModelIndex idx = createIndex(index, 0);
        setData(idx, checked, IsSelectedRole);
    }
}

bool TreeManager::openAndParseDvd(const QString &devicePath) {
    if (!DvdReader::instance().openAndParseDvd(devicePath)) {
        m_dvdTitle = tr("Fehler beim Lesen der DVD");
        emit dvdTitleChanged();
        return false;
    }

    m_dvdTitle = DvdReader::instance().getDvdTitle();
    emit dvdTitleChanged();
    return true;
}