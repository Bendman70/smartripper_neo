#pragma once

#include <QAbstractListModel>
#include <QVector>
#include <QPointer>
#include "MediaStreamData.h"

class StreamManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int activeStreamIndex READ activeStreamIndex WRITE setActiveStreamIndex NOTIFY activeStreamIndexChanged)

public:
    enum StreamRoles {
        StreamIndexRole = Qt::UserRole + 1,
        StreamTypeRole,
        TypeRole,
        IsCheckedRole,
        TargetCodecRole,
        CodecRole,
        ChannelsRole,
        LangRole,
        DelayRole,
        FiltersRole,
        StreamObjectRole,
        IsSelectedRole,
        StreamIdRole,
        LangNameRole,
        Details1Role,
        Details2Role,
        Details3Role,
        CodecSummaryRole
    };

    explicit StreamManager(QObject *parent = nullptr);

    // QAbstractListModel Interface Überschreibungen
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    QHash<int, QByteArray> roleNames() const override;

    // Stream-Verwaltung für den aktiven Job/PGC
    void setStreams(const QVector<MediaStreamData*> &streams);
    void clearStreams();

    int activeStreamIndex() const { return m_activeStreamIndex; }
    Q_INVOKABLE void setActiveStreamIndex(int index);

    Q_INVOKABLE void setStreamChecked(int streamIndex, bool checked);
    Q_INVOKABLE void setStreamCodec(int streamIndex, const QString &codecName);

    MediaStreamData* getStream(int index) const;

signals:
    void activeStreamIndexChanged();

private:
    QVector<QPointer<MediaStreamData>> m_streams;
    int m_activeStreamIndex = -1;
};