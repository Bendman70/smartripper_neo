#pragma once

#include <QAbstractListModel>
#include <QList>
#include "TitleNode.h"

/**
 * @class TreeManager
 * @brief Verwaltet den hierarchischen Struktur-Baum für das UI (WorkerPanel).
 *
 * Der TreeManager stellt ein QAbstractListModel bereit, das die ausgelesenen
 * Discs, Titel, Program Chains (Chains) und Angles (`Disc -> Title -> Chain -> Angle`)
 * flach für eine QML-ListView aufbereitet, sortiert und darstellt.
 */
class TreeManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString dvdTitle READ dvdTitle NOTIFY dvdTitleChanged)

public:
    /// @brief Rollen für den Zugriff auf Node-Eigenschaften aus QML.
    enum Roles {
        TitleIndexRole = Qt::UserRole + 1,
        AngleCountRole,
        TitleNameRole,
        DurationRole,
        NodeObjectRole,
        IndentRole,          // Qt::UserRole + 6
        HasChildrenRole,     // Qt::UserRole + 7
        IsExpandedRole,      // Qt::UserRole + 8
        IsSelectedRole,      // Qt::UserRole + 9
        IsBoldRole,          // Qt::UserRole + 10
        PgcIndexRole,        // Qt::UserRole + 11
        IsVisibleRole,       // Qt::UserRole + 12
        IsEnabledRole        // Qt::UserRole + 13
    };

    /**
     * @brief Konstruktor für den TreeManager.
     * @param parent QObject Elternobjekt.
     */
    explicit TreeManager(QObject *parent = nullptr);

    /// @brief Gibt den aktuellen DVD-Gesamttitel zurück.
    QString dvdTitle() const { return m_dvdTitle; }

    /// @brief Liefert die Anzahl der Knoten im Baum.
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    /// @brief Liefert die Daten für eine bestimmte Rolle an einem Tabellenindex.
    QVariant data(const QModelIndex &index, int role) const override;

    /// @brief Registriert die Rollen-Namen für QML.
    QHash<int, QByteArray> roleNames() const override;

    /**
     * @brief Öffnet und parst eine DVD direkt über den Pfad.
     * @param devicePath Pfad zum Laufwerk oder Medium.
     * @return true bei Erfolg, ansonsten false.
     */
    Q_INVOKABLE bool openAndParseDvd(const QString &devicePath);

    /**
     * @brief Fügt einen bestimmten Titel als Job hinzu.
     * @param titleIndex Index des Titels.
     * @param angleIndex Index des Angles (Standard: 1).
     */
    Q_INVOKABLE void addTitleAsJob(int titleIndex, int angleIndex = 1);

    /**
     * @brief Baut den Baum komplett neu aus dem MediaJobManager auf.
     *
     * Berücksichtigt dabei alle erfolgreich abgeschlossenen Discs, sortiert diese
     * strikt nach ihrem Disc-Index und verwendet den echten DVD-Namen für die Header.
     */
    Q_INVOKABLE void rebuildFromJobManager();

    /**
     * @brief Leert den gesamten Baum.
     */
    Q_INVOKABLE void clearTree();

    /**
     * @brief Klappt einen Knoten im Baum ein oder aus.
     * @index Index des betroffenen Knotens.
     */
    Q_INVOKABLE void toggleNode(int index);

    /**
     * @brief Markiert einen Knoten als selektiert.
     * @param index Index des Knotens.
     */
    Q_INVOKABLE void setSelectedNode(int index);

    Q_INVOKABLE void setNodeChecked(int index, bool checked);

    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

signals:
    /// @brief Signal, das bei Änderung des DVD-Titels ausgelöst wird.
    void dvdTitleChanged();

private:
    QString m_dvdTitle; ///< Aktueller Name der geladenen DVD / des Mediums
    QList<TitleNode*> m_nodes; ///< Liste aller Baumknoten für die Darstellung
};