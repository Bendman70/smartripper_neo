#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

struct MediaFilterData {
    Q_GADGET
    Q_PROPERTY(QString filterName MEMBER filterName)
    Q_PROPERTY(QString arguments MEMBER arguments)
    Q_PROPERTY(bool enabled MEMBER enabled)
public:
    QString filterName;
    QString arguments;
    bool enabled = true;
};
Q_DECLARE_METATYPE(MediaFilterData)

class MediaStreamData : public QObject {
    Q_OBJECT
    Q_PROPERTY(int streamIndex READ streamIndex CONSTANT)
    Q_PROPERTY(QString streamType READ streamType CONSTANT)
    Q_PROPERTY(QString type READ streamType CONSTANT)
    Q_PROPERTY(bool isChecked READ isChecked WRITE setIsChecked NOTIFY isCheckedChanged)
    Q_PROPERTY(QString targetCodec READ targetCodec WRITE setTargetCodec NOTIFY targetCodecChanged)
    Q_PROPERTY(QString codec READ codec WRITE setCodec NOTIFY codecChanged)
    Q_PROPERTY(int channels READ channels WRITE setChannels NOTIFY channelsChanged)
    Q_PROPERTY(QString lang READ lang WRITE setLang NOTIFY langChanged)
    Q_PROPERTY(int delay READ delay WRITE setDelay NOTIFY delayChanged)
    Q_PROPERTY(QVariantList filters READ filters NOTIFY filtersChanged)

public:
    MediaStreamData(int index, const QString &type, const QString &codec = "", int channels = 0, const QString &lang = "", int delay = 0, QObject *parent = nullptr);

    int streamIndex() const { return m_streamIndex; }
    QString streamType() const { return m_streamType; }

    bool isChecked() const { return m_isChecked; }
    void setIsChecked(bool checked);

    QString targetCodec() const { return m_targetCodec; }
    void setTargetCodec(const QString &codec);

    QString codec() const { return m_codec; }
    void setCodec(const QString &codec);

    int channels() const { return m_channels; }
    void setChannels(int channels);

    QString lang() const { return m_lang; }
    void setLang(const QString &lang);

    int delay() const { return m_delay; }
    void setDelay(int delay);

    QVariantList filters() const { return m_filters; }
    void setFilters(const QVariantList &filters);

    Q_INVOKABLE void addFilter(const QString &name, const QString &args);
    Q_INVOKABLE void removeFilter(int index);

signals:
    void isCheckedChanged();
    void targetCodecChanged();
    void codecChanged();
    void channelsChanged();
    void langChanged();
    void delayChanged();
    void filtersChanged();

private:
    int m_streamIndex;
    QString m_streamType;
    bool m_isChecked = true;
    QString m_targetCodec;
    QString m_codec;
    int m_channels = 0;
    QString m_lang;
    int m_delay = 0;
    QVariantList m_filters;
};
