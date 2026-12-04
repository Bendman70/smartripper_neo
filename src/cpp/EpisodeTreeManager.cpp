#include "EpisodeTreeManager.h"
#include "MediaJobManager.h"
#include "MediaDisc.h"
#include "RipJob.h"
#include "MediaEpisodes.h"
#include <QDebug>
#include <algorithm>

EpisodeTreeManager::EpisodeTreeManager(QObject *parent)
    : QAbstractListModel(parent) {}

int EpisodeTreeManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_nodes.size();
}

QVariant EpisodeTreeManager::data(const QModelIndex &index, int role) const {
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
    case IsCheckedRole:   return node->isSelected();
    default: return node->titleName();
    }
}

bool EpisodeTreeManager::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || index.row() >= m_nodes.size()) return false;

    auto node = m_nodes.at(index.row());
    if (!node) return false;

    if (role == IsCheckedRole || role == IsSelectedRole) {
        node->setIsSelected(value.toBool());

        if (node->indent() > 0) {
            int discNumber = node->titleIndex();
            int episodeNumber = node->pgcIndex();
            MediaJobManager::instance().setEpisodeSelectedStatus(discNumber, episodeNumber, value.toBool());
        }

        emit dataChanged(index, index, {role});
        return true;
    }

    if (role == TitleNameRole) {
        QString newTitle = value.toString();
        newTitle.remove('[');
        newTitle.remove(']');
        node->setTitleName(newTitle);

        if (node->indent() > 0) {
            int epNum = node->pgcIndex();
            auto &jobMgr = MediaJobManager::instance();
            for (auto *obj : jobMgr.mediaEpisodes()) {
                auto *container = qobject_cast<MediaEpisodes*>(obj);
                if (container) {
                    container->setEpisodeRawTitle(epNum, newTitle);
                }
            }
        }

        emit dataChanged(index, index, {TitleNameRole});
        return true;
    }

    return false;
}

Qt::ItemFlags EpisodeTreeManager::flags(const QModelIndex &index) const {
    if (!index.isValid()) return Qt::NoItemFlags;
    return QAbstractListModel::flags(index) | Qt::ItemIsEditable;
}

QHash<int, QByteArray> EpisodeTreeManager::roleNames() const {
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
        {IsCheckedRole, "isChecked"}
    };
}

void EpisodeTreeManager::rebuildFromJobManager() {
    beginResetModel();
    qDeleteAll(m_nodes);
    m_nodes.clear();

    auto &jobMgr = MediaJobManager::instance();
    const auto &episodeContainers = jobMgr.mediaEpisodes();
    const auto &discs = jobMgr.discs();

    // Nach Disc-Nummer sortieren
    QList<MediaEpisodes*> sortedContainers;
    for (auto *obj : episodeContainers) {
        auto *container = qobject_cast<MediaEpisodes*>(obj);
        if (container) sortedContainers.append(container);
    }

    std::sort(sortedContainers.begin(), sortedContainers.end(), [](MediaEpisodes* a, MediaEpisodes* b) {
        return a->discNumber() < b->discNumber();
    });

    for (auto *container : sortedContainers) {
        // Finde die Rip-Jobs der korrespondierenden Disc, um isExportedToTs zu prüfen
        QList<RipJob*> discJobs;
        for (auto *discObj : discs) {
            auto *disc = qobject_cast<MediaDisc*>(discObj);
            if (disc && disc->discIndex() == container->discNumber()) {
                discJobs = disc->jobs();
                break;
            }
        }

        // Filtere die Episoden anhand der harten PGC-Verlinkung (sourceTitleNumber & sourcePgcNumber)
        QList<Episode> validEpisodes;
        for (const auto &ep : container->episodes()) {
            bool isExportedPgc = false;

            for (RipJob *job : discJobs) {
                if (job && job->titleIndex() == ep.sourceTitleNumber && job->chainIndex() == ep.sourcePgcNumber) {
                    isExportedPgc = job->isExportedToTs();
                    break;
                }
            }

            if (isExportedPgc) {
                validEpisodes.append(ep);
            }
        }

        if (validEpisodes.isEmpty()) continue;

        // 1. Disc-Header für die rechte Seite erzeugen (ohne Klammern)
        QString discHeaderText = QString("Disc %1: %2").arg(container->discNumber()).arg(container->seriesName());
        discHeaderText.remove('[');
        discHeaderText.remove(']');

        auto *discNode = new TitleNode(container->discNumber(), 0, validEpisodes.size(), "", discHeaderText, this);
        discNode->setIsHeader(true);
        discNode->setExpanded(true);
        discNode->setIndent(0);
        discNode->setHasChildren(validEpisodes.size() > 0);
        m_nodes.append(discNode);

        // 2. Nur die verlinkten, exportierten Episoden als Kinder anhängen
        for (const auto &ep : validEpisodes) {
            QString epText = ep.rawTitle.isEmpty() ? QString("Episode %1").arg(ep.episodeNumber) : ep.rawTitle;
            epText.remove('[');
            epText.remove(']');

            auto *epNode = new TitleNode(container->discNumber(), ep.episodeNumber, 1, "", epText, this);
            epNode->setIndent(1);
            epNode->setIsVisible(true);
            epNode->setIsSelected(ep.selected);
            m_nodes.append(epNode);
        }
    }

    endResetModel();
}

void EpisodeTreeManager::clearTree() {
    beginResetModel();
    qDeleteAll(m_nodes);
    m_nodes.clear();
    endResetModel();
}

void EpisodeTreeManager::toggleNode(int index) {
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

void EpisodeTreeManager::setSelectedNode(int index) {
    if (index >= 0 && index < m_nodes.size()) {
        auto *node = m_nodes.at(index);
        if (node && !node->isBold()) {
            bool newState = !node->isSelected();
            node->setIsSelected(newState);
            emit dataChanged(createIndex(index, 0), createIndex(index, 0), {IsSelectedRole});
        }
    }
}

void EpisodeTreeManager::setEpisodeChecked(int index, bool checked) {
    if (index >= 0 && index < m_nodes.size()) {
        auto *node = m_nodes.at(index);
        if (node) {
            node->setIsSelected(checked);
            emit dataChanged(createIndex(index, index), createIndex(index, index), {IsCheckedRole, IsSelectedRole});
        }
    }
}

void EpisodeTreeManager::renameEpisode(int index, const QString &newTitle) {
    if (index >= 0 && index < m_nodes.size()) {
        QModelIndex idx = createIndex(index, 0);
        setData(idx, newTitle, TitleNameRole);
    }
}