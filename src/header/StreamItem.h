#pragma once

#include <QObject>
#include <QString>

class StreamItem : public QObject {
    Q_OBJECT
    Q_PROPERTY(int streamIndex READ streamIndex CONSTANT)
    Q_PROPERTY(QString streamType READ streamType CONSTANT)
    Q_PROPERTY(bool isChecked READ isChecked WRITE setIsChecked NOTIFY isCheckedChanged)
    Q_PROPERTY(QString targetCodec READ targetCodec WRITE setTargetCodec NOTIFY targetCodecChanged)

public:
    StreamItem(int streamIndex, const QString &streamType, bool isChecked = true, const QString &targetCodec = "", QObject *parent = nullptr)
        : QObject(parent), m_streamIndex(streamIndex), m_streamType(streamType), m_isChecked(isChecked), m_targetCodec(targetCodec) {}

    int streamIndex() const { return m_streamIndex; }
    QString streamType() const { return m_streamType; }

    bool isChecked() const { return m_isChecked; }
    void setIsChecked(bool checked) {
        if (m_isChecked != checked) {
            m_isChecked = checked;
            emit isCheckedChanged();
        }
    }

    QString targetCodec() const { return m_targetCodec; }
    void setTargetCodec(const QString &codec) {
        if (m_targetCodec != codec) {
            m_targetCodec = codec;
            emit targetCodecChanged();
        }
    }

signals:
    void isCheckedChanged();
    void targetCodecChanged();

private:
    int m_streamIndex;
    QString m_streamType;
    bool m_isChecked;
    QString m_targetCodec;
};