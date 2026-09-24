#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <QMap>
#include <QVariantList>

struct FilterItem {
    QString filterId;
    QString filterName;
    QString streamType;
    QString filterConfigSummary;
};

struct FilterOptionItem {
    QString filterId;
    QString filterDisplayName;
};

class StreamFilterManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList activeFilterModel READ activeFilterModel NOTIFY activeFilterModelChanged)
    Q_PROPERTY(QVariantList availableFilterOptions READ availableFilterOptions NOTIFY availableFilterOptionsChanged)

public:
    explicit StreamFilterManager(QObject *parent = nullptr);

    QVariantList activeFilterModel() const;
    QVariantList availableFilterOptions() const;
    QString generateFilterGraphSegment(int streamIndex, const QString &inputLabel, const QString &outputLabel) const;

    Q_INVOKABLE void setActiveStream(int streamIndex, const QString &streamType);
    Q_INVOKABLE void prepareOptions();
    Q_INVOKABLE void addFilter(const QString &filterId);
    Q_INVOKABLE void removeFilter(int filterIndex);
    Q_INVOKABLE void clearAll();

signals:
    void activeFilterModelChanged();
    void availableFilterOptionsChanged();

private:
    void refreshActiveFilterView();
    QString generateFfmpegFilterString(int streamIndex) const;

    QMap<int, QVector<FilterItem>> m_streamFilters;
    int m_activeStreamIndex = -1;
    QString m_activeStreamType;

    QVector<FilterItem> m_currentActiveFilters;
    QVector<FilterOptionItem> m_currentAvailableOptions;
};