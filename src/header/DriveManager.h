#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

class DriveManager : public QObject {
    Q_OBJECT
public:
    static DriveManager& instance() {
        static DriveManager _instance;
        return _instance;
    }

    DriveManager(const DriveManager&) = delete;
    DriveManager& operator=(const DriveManager&) = delete;

    Q_INVOKABLE bool ejectDisk(const QString &targetPath = QString());
    Q_INVOKABLE QString getSystemMountPoint(const QString &devicePath = QString());
    Q_INVOKABLE QString prepareWorkingDirectory(const QString &dvdTitle);
    Q_INVOKABLE QString addDiscPath(int discIndex);
    Q_INVOKABLE QString getMovieDirPath() const { return m_movieDirPath; }
    Q_INVOKABLE bool isWorkingDirectoryPrepared() const { return !m_movieDirPath.isEmpty(); }
    Q_INVOKABLE bool cleanupWorkingDirectory(const QString &targetPath = QString());

signals:
    void mediaChanged();

private:
    explicit DriveManager(QObject *parent = nullptr);
    ~DriveManager() = default;

    void resetDriveHardware();

    QString m_movieDirPath;
    QTimer *m_pollTimer = nullptr;
    QString m_lastMountPoint;
};