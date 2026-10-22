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
    Q_PROPERTY(bool isDone READ isDone WRITE setIsDone NOTIFY isDoneChanged)
    Q_PROPERTY(int titleIndex MEMBER m_titleIndex CONSTANT)
    Q_PROPERTY(int chainIndex MEMBER m_chainIndex CONSTANT)
    Q_PROPERTY(int angleIndex MEMBER m_angleIndex CONSTANT)
    Q_PROPERTY(QString jobPath READ jobPath CONSTANT)
    Q_PROPERTY(QString outputFilename READ outputFilename WRITE setOutputFilename NOTIFY outputFilenameChanged)
    Q_PROPERTY(double progress READ progress WRITE setProgress NOTIFY progressChanged)
    Q_PROPERTY(bool exportedToTs READ exportedToTs WRITE setExportedToTs NOTIFY exportedToTsChanged)

public:
    enum StreamRoles {
        StreamIndexRole = Qt::UserRole + 1,
        StreamTypeRole,
        IsCheckedRole,
        TargetCodecRole,
        StreamObjectRole
    };

    // Konstruktoren
    MediaJob(int titleIndex, int chainIndex, int angleIndex, const QString &title = "", QObject *parent = nullptr);
    MediaJob(int titleIndex, int angleIndex, const QString &title = "", QObject *parent = nullptr);
    MediaJob(int titleIndex, const QString &title = "", QObject *parent = nullptr);
    MediaJob(int titleIndex, int chainIndex, int angleIndex, const QString &title = "", const QString &duration = "", QObject *parent = nullptr);

    ~MediaJob() override {
        qDeleteAll(m_chapters);
        m_chapters.clear();
    }

    QString title() const { return m_title; }
    void setTitle(const QString &t);

    QString jobPath() const;

    QString outputFilename() const { return m_outputFilename; }
    void setOutputFilename(const QString &fn);

    double progress() const { return m_progress; }
    void setProgress(double p);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void addStream(int index, const QString &type, const QString &codec, int channels = 0, const QString &lang = "", int delay = 0, bool isChecked = true);
    QList<MediaStreamData*> streams() const { return m_streams; }

    // Kapitel-Verwaltung direkt im Job
    QList<ChapterItem*> chapters() const { return m_chapters; }
    void addChapter(ChapterItem *chapter) {
        if (chapter && !m_chapters.contains(chapter)) {
            m_chapters.append(chapter);
        }
    }

    bool isSelected() const { return m_isSelected; }
    void setIsSelected(bool selected);

    bool isDone() const { return m_isDone; }
    void setIsDone(bool done) {
        if (m_isDone != done) {
            m_isDone = done;
            emit isDoneChanged();
        }
    }

    QString duration() const { return m_duration; }
    void setDuration(const QString &d);

    bool exportedToTs() const { return m_exportedToTs; }
    void setExportedToTs(bool exported);

signals:
    void titleChanged();
    void outputFilenameChanged();
    void progressChanged();
    void isSelectedChanged();
    void isDoneChanged();
    void durationChanged();
    void exportedToTsChanged();

private:
    bool m_exportedToTs = false;
    bool m_isSelected = false;
    bool m_isDone = false;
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