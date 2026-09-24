#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

struct TitleTreeNode {
    QString displayText;
    QString duration;
    int indent = 0;         // 0 = Title, 1 = PGC, 2 = Angle
    bool isBold = false;
    bool hasChildren = false;
    bool isExpanded = true;
    bool isSelected = false;
    bool isLastChild = false; // Ist dies das letzte Element auf seiner Ebene?
    int titleIndex = -1;
    int pgcIndex = -1;
    int angleIndex = -1;
};

class TitleTreeModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        DisplayTextRole = Qt::UserRole + 1,
        DurationRole,
        IndentRole,
        IsBoldRole,
        HasChildrenRole,
        IsExpandedRole,
        IsLastChildRole,
        TitleIndexRole,
        PgcIndexRole,
        AngleIndexRole,
        IsSelectedRole
    };

    explicit TitleTreeModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Methoden zum Befüllen und Steuern des Baums
    void setSourceNodes(QVector<TitleTreeNode> &nodes);

    Q_INVOKABLE void toggleNode(int row);
    Q_INVOKABLE void setSelectedNode(int rowIndex);
    Q_INVOKABLE void selectNodeByIndices(int titleIndex, int pgcIndex, int angleIndex);

private:
    void rebuildVisibleNodes();

    QVector<TitleTreeNode> m_allNodes;      // Enthält alle Roh-Knoten der DVD
    QVector<TitleTreeNode> m_visibleNodes;  // Enthält nur die aktuell sichtbaren Knoten (nach Einklapp-Status)
};