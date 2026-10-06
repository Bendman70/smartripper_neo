#pragma once

#include <QAbstractListModel>
#include <QList>
#include "DvdReader.h"
#include "TitleNode.h"

class TreeManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString dvdTitle READ dvdTitle NOTIFY dvdTitleChanged)

public:
    enum Roles {
        TitleIndexRole = Qt::UserRole + 1,
        AngleCountRole,
        TitleNameRole,
        DurationRole,
        NodeObjectRole
    };

    explicit TreeManager(QObject *parent = nullptr);

    QString dvdTitle() const { return m_dvdTitle; }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE bool openAndParseDvd(const QString &devicePath);
    Q_INVOKABLE void addTitleAsJob(int titleIndex, int angleIndex = 1);

    Q_INVOKABLE void rebuildFromJobManager();
    Q_INVOKABLE void clearTree();

    // --- NEU/WIEDER DA: Von QML erwartete Methoden ---
    Q_INVOKABLE void toggleNode(int index);
    Q_INVOKABLE void setSelectedNode(int index);

signals:
    void dvdTitleChanged();

private:
    QString m_dvdTitle = "Keine DVD geladen";
    QList<TitleNode*> m_nodes;
};