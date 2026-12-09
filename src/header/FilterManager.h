#pragma once

#include <QAbstractListModel>
#include <QVariantList>
#include <QString>
#include "MediaStreamData.h"

class FilterManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QVariantList availableFilterOptions READ availableFilterOptions NOTIFY availableFilterOptionsChanged)
    Q_PROPERTY(QAbstractItemModel* activeFilterModel READ activeFilterModel CONSTANT)
    Q_PROPERTY(int selectedFilterIndex READ selectedFilterIndex WRITE setSelectedFilterIndex NOTIFY selectedFilterIndexChanged)

public:
    enum FilterRoles {
        FilterNameRole = Qt::UserRole + 1,
        ArgumentsRole,
        EnabledRole,
        FilterDataRole,
        FilterConfigSummaryRole
    };

    explicit FilterManager(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setActiveStream(MediaStreamData *stream);

    QVariantList availableFilterOptions() const;
    QAbstractItemModel* activeFilterModel() const { return const_cast<FilterManager*>(this); }

    int selectedFilterIndex() const { return m_selectedFilterIndex; }
    void setSelectedFilterIndex(int index);

    Q_INVOKABLE void addFilter(const QString &filterName, const QString &arguments = "");
    Q_INVOKABLE void removeFilter(int index);
    Q_INVOKABLE void updateFilterParameter(int index, const QString &arguments);
    Q_INVOKABLE void prepareOptions();

signals:
    void availableFilterOptionsChanged();
    void selectedFilterIndexChanged();

private:
    void fetchAvailableFiltersFromFFmpeg();

    MediaStreamData *m_activeStream = nullptr;
    QVariantList m_availableFilterOptions;
    int m_selectedFilterIndex = -1;
};