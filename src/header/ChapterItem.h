#pragma once

#include <QObject>
#include <QString>

class ChapterItem : public QObject {
    Q_OBJECT
    Q_PROPERTY(int index READ index CONSTANT)
    Q_PROPERTY(QString startTime READ startTime CONSTANT)
    Q_PROPERTY(int startFrame READ startFrame CONSTANT)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)

public:
    ChapterItem(int index, const QString &startTime, int startFrame, const QString &name = "", QObject *parent = nullptr)
        : QObject(parent), m_index(index), m_startTime(startTime), m_startFrame(startFrame), m_name(name) {}

    int index() const { return m_index; }
    QString startTime() const { return m_startTime; }
    int startFrame() const { return m_startFrame; }

    QString name() const { return m_name; }
    void setName(const QString &n) {
        if (m_name != n) {
            m_name = n;
            emit nameChanged();
        }
    }

signals:
    void nameChanged();

private:
    int m_index;
    QString m_startTime;
    int m_startFrame;
    QString m_name;
};