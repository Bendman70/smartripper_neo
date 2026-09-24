#pragma once

#include <QObject>
#include <QString>

class DriveManager : public QObject {
    Q_OBJECT
public:
    explicit DriveManager(QObject *parent = nullptr);

    Q_INVOKABLE bool ejectDisk(const QString &targetPath = QString());
    Q_INVOKABLE QString getSystemMountPoint(const QString &devicePath = QString());
};