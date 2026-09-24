#include "DriveManager.h"
#include <QProcess>
#include <QDebug>

#if defined(Q_OS_LINUX)
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#elif defined(Q_OS_WIN)
// Windows-spezifische Header falls benötigt
#endif

DriveManager::DriveManager(QObject *parent) : QObject(parent) {}

bool DriveManager::ejectDisk(const QString &targetPath) {
    QString path = targetPath.trimmed();

#if defined(Q_OS_LINUX)
    // --- LINUX IMPLEMENTIERUNG ---
    if (path.startsWith("/media/") || path.startsWith("/mnt/")) {
        qDebug() << "[DriveManager] Linux: Mountpoint erkannt (" << path << "), verwende Fallback /dev/sr0.";
        path = "/dev/sr0";
    }
    if (path.isEmpty()) {
        path = "/dev/sr0";
    }

    qDebug() << "[DriveManager] Linux: Sende Eject-Befehl an:" << path;
    return QProcess::startDetached("eject", QStringList() << path);

#elif defined(Q_OS_WIN)
    // --- WINDOWS IMPLEMENTIERUNG ---
    if (path.isEmpty()) {
        path = "D:";
    }
    qDebug() << "[DriveManager] Windows: Werfe Laufwerk aus:" << path;

    // Beispiel via PowerShell Shell.Application (zuverlässig für Laufwerksauswurf unter Windows)
    QString cmd = QString("(New-Object -com Shell.Application).Namespace(17).ParseName('%1').InvokeVerb('Eject')").arg(path);
    return QProcess::startDetached("powershell", QStringList() << "-Command" << cmd);

#else
    qWarning() << "[DriveManager] Nicht unterstützte Plattform für Eject.";
    return false;
#endif
}

QString DriveManager::getSystemMountPoint(const QString &devicePath) {
    QString targetDevice = devicePath.trimmed();

#if defined(Q_OS_LINUX)
    // --- LINUX IMPLEMENTIERUNG (/proc/mounts auslesen) ---
    if (targetDevice.isEmpty()) {
        targetDevice = "/dev/sr0";
    }

    qDebug() << "[DriveManager] Linux: Suche Mountpoint für Gerät:" << targetDevice;
    QFile mountsFile("/proc/mounts");
    if (mountsFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&mountsFile);
        while (!in.atEnd()) {
            QString line = in.readLine();
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 2) {
                QString dev = parts.at(0);
                QString mountPoint = parts.at(1);

                if (dev == targetDevice || targetDevice.contains(dev)) {
                    qDebug() << "[DriveManager] Linux: Gefundener Mountpoint:" << mountPoint;
                    return mountPoint;
                }
            }
        }
        mountsFile.close();
    }
    return targetDevice;

#elif defined(Q_OS_WIN)
    // --- WINDOWS IMPLEMENTIERUNG ---
    if (targetDevice.isEmpty()) {
        targetDevice = "D:\\";
    }
    qDebug() << "[DriveManager] Windows: Gegebener Pfad/Laufwerk:" << targetDevice;
    return targetDevice;

#else
    return targetDevice;
#endif
}