#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QObject>
#include "TitleNode.h" // Nutzen wir vorerst als einheitliche Node-Struktur für beide Bäume

class EpisodeTreeManager : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        TitleIndexRole = Qt::UserRole + 1, // Hier als EpisodeNumber genutzt
        AngleCountRole,
        TitleNameRole,
        DurationRole,
        NodeObjectRole,
        IndentRole,
        HasChildrenRole,
        IsExpandedRole,
        IsSelectedRole,
        IsBoldRole,
        PgcIndexRole,
        IsVisibleRole,
        IsCheckedRole // Speziell für das eigene selected-Flag der Episode
    };

    explicit EpisodeTreeManager(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    /**
     * @brief Baut den Baum komplett neu aus den MediaEpisodes des MediaJobManagers auf.
     */
    Q_INVOKABLE void rebuildFromJobManager();

    /**
     * @brief Leert den gesamten Episoden-Baum.
     */
    Q_INVOKABLE void clearTree();

    /**
     * @brief Klappt einen Knoten im Baum ein oder aus.
     */
    Q_INVOKABLE void toggleNode(int index);

    /**
     * @brief Markiert einen Knoten als selektiert.
     */
    Q_INVOKABLE void setSelectedNode(int index);

    /**
     * @brief Setzt den Selektionsstatus (Checkbox) für eine Episode.
     */
    Q_INVOKABLE void setEpisodeChecked(int index, bool checked);

    /**
     * @brief Benennt eine Episode um (rawTitle ändern).
     */
    Q_INVOKABLE void renameEpisode(int index, const QString &newTitle);

private:
    QList<TitleNode*> m_nodes; ///< Liste aller Baumknoten für die Darstellung
};