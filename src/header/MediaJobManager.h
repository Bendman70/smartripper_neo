#ifndef MEDIAJOBMANAGER_H
#define MEDIAJOBMANAGER_H

#include <QAbstractListModel>
#include <QList>
#include "MediaJob.h"
#include "DvdReader.h"
#include "DriveManager.h"

class MediaDisc : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString discName READ discName CONSTANT)
    Q_PROPERTY(QString targetPath READ targetPath CONSTANT)

public:
    MediaDisc(const QString &discName, const QString &targetPath, QObject *parent = nullptr)
        : QObject(parent), m_discName(discName), m_targetPath(targetPath) {}

    ~MediaDisc() {
        qDeleteAll(m_jobs);
        m_jobs.clear();
    }

    QString discName() const { return m_discName; }
    QString targetPath() const { return m_targetPath; }

    QList<MediaJob*>& jobs() { return m_jobs; }
    const QList<MediaJob*>& jobs() const { return m_jobs; }

    void setJobs(const QList<MediaJob*> &jobs) {
        qDeleteAll(m_jobs);
        m_jobs = jobs;
    }

private:
    QString m_discName;
    QString m_targetPath;
    QList<MediaJob*> m_jobs;
};

class MediaJobManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QList<QObject*> discs READ discs NOTIFY discsChanged)
    Q_PROPERTY(int activeDiscIndex READ activeDiscIndex WRITE setActiveDiscIndex NOTIFY activeDiscIndexChanged)
    Q_PROPERTY(MediaJob* activeJob READ activeJob NOTIFY activeJobChanged)
    Q_PROPERTY(QString dvdName READ dvdName WRITE setDvdName NOTIFY dvdNameChanged)

public:
    static MediaJobManager& instance() {
        static MediaJobManager _instance;
        return _instance;
    }

    MediaJobManager(const MediaJobManager&) = delete;
    MediaJobManager& operator=(const MediaJobManager&) = delete;
    MediaJobManager(MediaJobManager&&) = delete;
    MediaJobManager& operator=(MediaJobManager&&) = delete;

    enum JobRoles {
        TitleIndexRole = Qt::UserRole + 1,
        ChainIndexRole,
        AngleIndexRole,
        TitleRole,
        OutputFilenameRole,
        ProgressRole,
        JobObjectRole
    };

    ~MediaJobManager() override;

    // QAbstractListModel Interface (bezieht sich auf Jobs der aktiven Disc)
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Disc Management
    Q_INVOKABLE MediaDisc* addDisc(const QString &dvdTitle, const QString &targetPath);
    Q_INVOKABLE void removeDisc(int index);
    Q_INVOKABLE void clearAll();
    Q_INVOKABLE void setActiveDiscIndex(int index);

    QList<QObject*> discs() const { return m_discs; }
    int activeDiscIndex() const { return m_activeDiscIndex; }
    MediaDisc* activeDisc() const;

    // Aktiver Job Management (in der aktiven Disc)
    MediaJob* activeJob() const;
    Q_INVOKABLE void setActiveJobIndex(int index);

    // Job Zugriffe (auf die aktive Disc bezogen)
    Q_INVOKABLE MediaJob* addJob(int titleIndex, int chainIndex, int angleIndex, const QString &title, const QString &duration = "");
    void setJobs(const QList<MediaJob*> &jobs);
    void clearJobs();
    QList<MediaJob*> jobs() const;

    // Export & Auswahl
    Q_INVOKABLE void exportModelToLog(bool writeToLog = true, bool saveToFile = false);
    Q_INVOKABLE void setMovieSelection(int titleNumber, int pgcNumber, int angleNumber);
    Q_INVOKABLE void setSeriesSelection(int titleNumber, int pgcNumber);

    QString dvdName() const { return m_dvdName; }
    void setDvdName(const QString &name);

signals:
    void discsChanged();
    void activeDiscIndexChanged();
    void activeJobChanged();
    void appendToConsole(const QString &message);
    void dvdNameChanged();

private:
    explicit MediaJobManager(QObject *parent = nullptr);

    QList<QObject*> m_discs; // Hält MediaDisc* Instanzen
    int m_activeDiscIndex = -1;
    int m_activeIndex = -1;
    QString m_dvdName;
};

#endif // MEDIAJOBMANAGER_H