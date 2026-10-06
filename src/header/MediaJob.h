#pragma once

#include <QAbstractListModel>
#include <QObject>
#include <QList>
#include <QString>
#include "MediaStreamData.h"
#include "ChapterItem.h"

class MediaJob : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString title READ title WRITE setTitle NOTIFY titleChanged)
    Q_PROPERTY(bool isSelected READ isSelected WRITE setIsSelected NOTIFY isSelectedChanged)
    Q_PROPERTY(int titleIndex MEMBER m_titleIndex CONSTANT)
    Q_PROPERTY(int chainIndex MEMBER m_chainIndex CONSTANT)
    Q_PROPERTY(int angleIndex MEMBER m_angleIndex CONSTANT)
    Q_PROPERTY(QString jobPath READ jobPath CONSTANT)
    Q_PROPERTY(QString outputFilename READ outputFilename WRITE setOutputFilename NOTIFY outputFilenameChanged)
    Q_PROPERTY(double progress READ progress WRITE setProgress NOTIFY progressChanged)

public:
    enum StreamRoles {
        StreamIndexRole = Qt::UserRole + 1,
        StreamTypeRole,
        IsCheckedRole,
        TargetCodecRole,
        StreamObjectRole
    };

    // 1. Voller Konstruktor (Title, Chain, Angle, Name)
    MediaJob(int titleIndex, int chainIndex, int angleIndex, const QString &title = "", QObject *parent = nullptr);

    // 2. Überladung ohne Chain (Standard-Chain = 1, z.B. direkt Title -> Angle)
    MediaJob(int titleIndex, int angleIndex, const QString &title = "", QObject *parent = nullptr);

    // 3. Überladung nur mit Title (Chain = 1, Angle = 1, z.B. für einfache Filme)
    MediaJob(int titleIndex, const QString &title = "", QObject *parent = nullptr);

    MediaJob(int titleIndex, int chainIndex, int angleIndex, const QString &title = "", const QString &duration = "", QObject *parent = nullptr);

    QString title() const { return m_title; }
    void setTitle(const QString &t);

    QString jobPath() const; // Hier war die Deklaration im Header zu viel des Guten / fehlte

    QString outputFilename() const { return m_outputFilename; }
    void setOutputFilename(const QString &fn);

    double progress() const { return m_progress; }
    void setProgress(double p);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void addStream(int index, const QString &type, const QString &codec, int channels = 0, const QString &lang = "", int delay = 0, bool isChecked = true);
    QList<MediaStreamData*> streams() const { return m_streams; }

    QList<ChapterItem*> chapters() const { return m_chapters; }
    void addChapter(ChapterItem *chapter) { m_chapters.append(chapter); }

    bool isSelected() const { return m_isSelected; }
    void setIsSelected(bool selected);

    QString duration() const { return m_duration; }
    void setDuration(const QString &d);
signals:
    void titleChanged();
    void outputFilenameChanged();
    void progressChanged();
    void isSelectedChanged();
    void durationChanged();

private:
    bool m_isSelected = false;
    int m_titleIndex;
    int m_chainIndex;
    int m_angleIndex;
    QString m_title;
    QString m_outputFilename;
    QString m_duration;
    double m_progress = 0.0;
    QList<MediaStreamData*> m_streams;
    QList<ChapterItem*> m_chapters;
};