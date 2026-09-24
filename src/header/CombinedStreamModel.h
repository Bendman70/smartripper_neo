#pragma once

#include <QAbstractListModel>
#include <QVector>
#include "CombinedStreamItem.h"

class CombinedStreamModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum StreamRoles {
        IsCheckedRole = Qt::UserRole + 1,
        StreamTypeRole,
        StreamIdRole,
        LangNameRole,
        Details1Role,
        Details2Role,
        Details3Role,
        IsSelectedRole,
        OriginalIndexRole
    };
    Q_ENUM(StreamRoles)

    explicit CombinedStreamModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Methoden zur Datenverwaltung
    void setStreams(const QVector<CombinedStreamItem> &streams);
    QVector<CombinedStreamItem> streams() const;
    void selectStream(int index);

    CombinedStreamItem getItem(int index) const;

private:
    QVector<CombinedStreamItem> m_streams;
};