#include "TitleTreeModel.h"

TitleTreeModel::TitleTreeModel(QObject *parent)
    : QAbstractListModel(parent) {}

int TitleTreeModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid())
        return 0;
    return m_visibleNodes.size();
}

QVariant TitleTreeModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_visibleNodes.size())
        return QVariant();

    const auto &node = m_visibleNodes[index.row()];

    switch (role) {
    case DisplayTextRole: return node.displayText;
    case DurationRole:
        qDebug() << "Sende Duration an QML:" << node.duration;
        return node.duration;
    case IndentRole:      return node.indent;
    case IsBoldRole:      return node.isBold;
    case HasChildrenRole: return node.hasChildren;
    case IsExpandedRole:  return node.isExpanded;
    case TitleIndexRole:  return node.titleIndex;
    case PgcIndexRole:    return node.pgcIndex;
    case AngleIndexRole:  return node.angleIndex;
    case IsLastChildRole: return node.isLastChild; // (Falls im Enum vorhanden)
    case IsSelectedRole:  return node.isSelected; // (Vorausgesetzt, dein TitleTreeNode struct hat ein 'bool isSelected = false;')
    default:              return QVariant();
    }

}

QHash<int, QByteArray> TitleTreeModel::roleNames() const {
    QHash<int, QByteArray> roles = QAbstractItemModel::roleNames();
    roles[DisplayTextRole] = "displayText";
    roles[DurationRole]    = "duration";
    roles[IndentRole]      = "indent";
    roles[IsBoldRole]      = "isBold";
    roles[HasChildrenRole] = "hasChildren";
    roles[IsExpandedRole]  = "isExpanded";
    roles[TitleIndexRole]  = "titleIndex";
    roles[PgcIndexRole]    = "pgcIndex";
    roles[AngleIndexRole]  = "angleIndex";
    roles[IsLastChildRole] = "isLastChild";
    roles[IsSelectedRole]  = "isSelected";
    return roles;
}

// Wichtig: Hier darf kein 'const' vor QVector stehen, damit wir die Werte anpassen dürfen!
void TitleTreeModel::setSourceNodes(QVector<TitleTreeNode> &nodes) {
    beginResetModel();

    // Übernehme den alten isExpanded-Zustand, falls Knoten bereits existierten
    for (int i = 0; i < nodes.size(); ++i) {
        for (auto it = m_allNodes.cbegin(); it != m_allNodes.cend(); ++it) {
            if (it->indent == nodes[i].indent &&
                it->titleIndex == nodes[i].titleIndex &&
                it->pgcIndex == nodes[i].pgcIndex &&
                it->angleIndex == nodes[i].angleIndex) {
                nodes[i].isExpanded = it->isExpanded;
                break;
            }
        }
    }

    m_allNodes = nodes;
    rebuildVisibleNodes();
    endResetModel();
}

void TitleTreeModel::toggleNode(int row) {
    if (row < 0 || row >= m_visibleNodes.size())
        return;

    auto &visNode = m_visibleNodes[row];
    if (!visNode.hasChildren)
        return;

    visNode.isExpanded = !visNode.isExpanded;

    for (auto &node : m_allNodes) {
        if (node.indent == visNode.indent &&
            node.titleIndex == visNode.titleIndex &&
            node.pgcIndex == visNode.pgcIndex) {
            node.isExpanded = visNode.isExpanded;
            break;
        }
    }

    beginResetModel();
    rebuildVisibleNodes();
    endResetModel();
}

void TitleTreeModel::rebuildVisibleNodes() {
    m_visibleNodes.clear();
    bool skipPgcGroup = false;

    for (int i = 0; i < m_allNodes.size(); ++i) {
        const auto &node = m_allNodes[i];

        if (node.indent == 0) {
            skipPgcGroup = !node.isExpanded;
            m_visibleNodes.append(node);
        } else if (node.indent == 1) {
            if (skipPgcGroup) continue;
            m_visibleNodes.append(node);
        } else if (node.indent == 2) {
            if (!m_visibleNodes.isEmpty() && m_visibleNodes.last().indent == 1 && !m_visibleNodes.last().isExpanded) {
                continue;
            }
            if (skipPgcGroup) continue;
            m_visibleNodes.append(node);
        }
    }
}

void TitleTreeModel::setSelectedNode(int rowIndex) {
    if (rowIndex < 0 || rowIndex >= m_visibleNodes.size())
        return;

    int firstChanged = -1;
    int lastChanged = -1;

    // 1. Nur der exakte Listenindex wird auf true gesetzt, alle anderen auf false!
    for (int i = 0; i < m_visibleNodes.size(); ++i) {
        bool match = (i == rowIndex);

        if (m_visibleNodes[i].isSelected != match) {
            m_visibleNodes[i].isSelected = match;

            if (firstChanged == -1) firstChanged = i;
            lastChanged = i;
        }
    }

    // 2. Auch in m_allNodes aktualisieren (über eindeutige Kombi, damit es beim Auf-/Zuklappen stimmt)
    const auto &selectedNode = m_visibleNodes[rowIndex];
    for (auto &node : m_allNodes) {
        node.isSelected = (node.titleIndex == selectedNode.titleIndex &&
                           node.pgcIndex == selectedNode.pgcIndex &&
                           node.angleIndex == selectedNode.angleIndex &&
                           node.indent == selectedNode.indent &&
                           node.displayText == selectedNode.displayText);
    }

    // 3. Update an QML senden
    if (firstChanged != -1 && lastChanged != -1) {
        QModelIndex topLeft = index(firstChanged, 0);
        QModelIndex bottomRight = index(lastChanged, 0);
        emit dataChanged(topLeft, bottomRight, {IsSelectedRole});
    }
}

void TitleTreeModel::selectNodeByIndices(int titleIndex, int pgcIndex, int angleIndex) {
    int firstChanged = -1;
    int lastChanged = -1;

    // 1. In m_visibleNodes suchen und isSelected setzen
    for (int i = 0; i < m_visibleNodes.size(); ++i) {
        auto &node = m_visibleNodes[i];
        // Prüfen, ob der Knoten übereinstimmt (je nachdem, ob Angle/PGC relevant ist)
        bool match = (node.titleIndex == titleIndex &&
                      node.pgcIndex == pgcIndex &&
                      node.angleIndex == angleIndex);

        if (node.isSelected != match) {
            node.isSelected = match;
            if (firstChanged == -1) firstChanged = i;
            lastChanged = i;
        }
    }

    // 2. Auch in m_allNodes aktualisieren
    for (auto &node : m_allNodes) {
        node.isSelected = (node.titleIndex == titleIndex &&
                           node.pgcIndex == pgcIndex &&
                           node.angleIndex == angleIndex);
    }

    // 3. UI benachrichtigen, damit die Zeile neu gezeichnet wird
    if (firstChanged != -1 && lastChanged != -1) {
        QModelIndex topLeft = index(firstChanged, 0);
        QModelIndex bottomRight = index(lastChanged, 0);
        emit dataChanged(topLeft, bottomRight, {IsSelectedRole});
    }
}