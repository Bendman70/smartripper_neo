#pragma once

#include <QAbstractListModel>
#include <QMap>
#include <QVariantList>
#include "FilterItem.h"

class FilterManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QVariantList availableFilterOptions READ availableFilterOptions NOTIFY availableFilterOptionsChanged)

public:
    enum FilterRoles {
        FilterIdRole = Qt::UserRole + 1,
        DisplayNameRole,
        ParametersRole,
        FilterObjectRole
    };

    explicit FilterManager(QObject *parent = nullptr);

    // QAbstractListModel Override für QML-Ansichten der Filterkette
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QVariantList availableFilterOptions() const;

    // Workflow-Methoden
    Q_INVOKABLE void setActiveStream(int streamIndex, const QString &streamType);
    Q_INVOKABLE void prepareOptions();
    Q_INVOKABLE void addFilter(const QString &filterId, const QString &displayName = "");
    Q_INVOKABLE void removeFilter(int filterIndex);
    Q_INVOKABLE void updateFilterParameter(int index, const QString &key, const QVariant &value);
    Q_INVOKABLE void fetchAvailableFiltersFromFFmpeg();
    Q_INVOKABLE void addFilterWithOptions(const QString &filterId, const QString &displayName, const QVariantMap &parameters);

    Q_INVOKABLE QString generateFilterGraphSegment(int streamIndex, const QString &inLabel, const QString &outLabel) const;

signals:
    void availableFilterOptionsChanged();

private:
    int m_activeStreamIndex = -1;
    QString m_activeStreamType;
    QVariantList m_availableFilterOptions;

    // Speichert pro Stream-Index die Liste der aktiven Filter-Items
    QMap<int, QList<FilterItem*>> m_streamFilters;
};