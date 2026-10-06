#include "DriveManager.h"
#include "SettingsManager.h"
#include <QProcess>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>

#if defined(Q_OS_LINUX)
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/cdrom.h>
#elif defined(Q_OS_WIN)
// Windows-spezifische Header falls benötigt
#endif

DriveManager::DriveManager(QObject *parent) : QObject(parent) {
    // Hardware-Reset direkt beim Start ausführen, um den Laufwerks-Cache zu leeren
    resetDriveHardware();

    // Timer einrichten, der alle 3 Sekunden prüft, ob sich das Medium geändert hat[cite: 7]
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(3000);
    connect(m_pollTimer, &QTimer::timeout, this, [this]() {
        QString currentMount = getSystemMountPoint();
        if (currentMount != m_lastMountPoint) {
            qDebug() << "[DriveManager] Medienwechsel detektiert! Alt:" << m_lastMountPoint << "Neu:" << currentMount;
            m_lastMountPoint = currentMount;
            emit mediaChanged(); // Signal absetzen[cite: 7]
        }
    });
    m_pollTimer->start();
}

void DriveManager::resetDriveHardware() {
#if defined(Q_OS_LINUX)
    QString devicePath = "/dev/sr0";
    int fd = open(devicePath.toUtf8().constData(), O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        devicePath = "/dev/cdrom";
        fd = open(devicePath.toUtf8().constData(), O_RDONLY | O_NONBLOCK);
    }

    if (fd >= 0) {
        if (ioctl(fd, CDROMCLOSETRAY) < 0) {
            qDebug() << "[DriveManager] ioctl(CDROMCLOSETRAY) - Schublade war bereits geschlossen oder nicht aktiv.";
        } else {
            qDebug() << "[DriveManager] Laufwerk per ioctl erfolgreich angesteuert (Cache-Reset).";
        }
        close(fd);
    } else {
        qDebug() << "[DriveManager] Konnte Laufwerk für ioctl-Reset nicht öffnen (/dev/sr0 oder /dev/cdrom).";
    }
#endif
}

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

    QString cmd = QString("(New-Object -com Shell.Application).Namespace(17).ParseName('%1').InvokeVerb('Eject')").arg(path);
    return QProcess::startDetached("powershell", QStringList() << "-Command" << cmd);

#else
    qWarning() << "[DriveManager] Nicht unterstützte Plattform für Eject.";
    return false;
#endif
}

QString DriveManager::getSystemMountPoint(const QString &devicePath) {
    Q_UNUSED(devicePath);

#if defined(Q_OS_LINUX)
    // Zuverlässige Erkennung über findmnt (analog zum DvdReader)
    QProcess process;
    process.start("findmnt", QStringList() << "-n" << "-r" << "-o" << "TARGET,SOURCE");

    if (!process.waitForFinished(1000)) {
        qDebug() << "[DriveManager] Fehler: findmnt Timeout!";
        return QString();
    }

    QString output = QString::fromUtf8(process.readAllStandardOutput());
    QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    for (const QString &line : lines) {
        QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        if (parts.size() < 2) continue;

        QString target = parts[0];
        QString source = parts[1];

        if (target.startsWith("/media/") || target.startsWith("/mnt/")) {
            bool isOpticalDevice = source.contains("sr") || source.contains("cdrom") || source.contains("dvd");
            bool hasVideoTs = QDir(target + "/VIDEO_TS").exists() || QDir(target + "/video_ts").exists();

            if (isOpticalDevice || hasVideoTs) {
                return target;
            }
        }
    }
    return QString(); // Nichts gefunden -> leerer String

#elif defined(Q_OS_WIN)
    QString targetDevice = devicePath.trimmed();
    if (targetDevice.isEmpty()) {
        targetDevice = "D:\\";
    }
    qDebug() << "[DriveManager] Windows: Gegebener Pfad/Laufwerk:" << targetDevice;
    return targetDevice;

#else
    return QString();
#endif
}

QString DriveManager::prepareWorkingDirectory(const QString &dvdTitle) {
    QString cleanTitle = dvdTitle.trimmed();
    if (cleanTitle.isEmpty()) {
        cleanTitle = "Unbenannter_Film";
    }

    // 1. Zentrales Arbeitsverzeichnis aus dem SettingsManager auslesen[cite: 7]
    QString basePath = SettingsManager::instance()->getSetting("start", "work_path").toString();
    if (basePath.isEmpty()) {
        basePath = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation) + "/SmartripperNeo";
    }

    QDir baseDir(basePath);
    if (!baseDir.exists()) {
        baseDir.mkpath(".");
    }

    // 2. Im zentralen Attribut abspeichern[cite: 7]
    m_movieDirPath = basePath + "/" + cleanTitle;
    QDir movieDir(m_movieDirPath);
    if (!movieDir.exists()) {
        movieDir.mkpath(".");
    }

    // 3. Prüfung der Pfadlängen[cite: 7]
#if defined(Q_OS_WIN)
    if (m_movieDirPath.length() > 180) {
        qWarning() << "[DriveManager] WARNUNG: Pfadlänge überschreitet unter Windows empfohlene Limits (" << m_movieDirPath.length() << " Zeichen).";
    }
#elif defined(Q_OS_LINUX)
    if (m_movieDirPath.length() > 300) {
        qWarning() << "[DriveManager] WARNUNG: Sehr langer Zielpfad unter Linux.";
    }
#endif

    qDebug() << "[DriveManager] Arbeitsverzeichnis (Titel-Ordner) erfolgreich vorbereitet:" << m_movieDirPath;
    return m_movieDirPath;
}

QString DriveManager::addDiscPath(int discIndex) {
    if (m_movieDirPath.isEmpty()) {
        qWarning() << "[DriveManager] m_movieDirPath ist leer! prepareWorkingDirectory muss vor addDiscPath aufgerufen werden.";
        return QString();
    }

    QDir movieDir(m_movieDirPath);
    if (!movieDir.exists()) {
        movieDir.mkpath(".");
    }

    QString discFolderName = QString("Disc_%1").arg(discIndex);
    QString targetDiscPath = m_movieDirPath + "/" + discFolderName;

    QDir targetDir(targetDiscPath);
    if (!targetDir.exists()) {
        targetDir.mkpath(".");
    }

    qDebug() << "[DriveManager] Disc-Verzeichnis erfolgreich erstellt für Index" << discIndex << ":" << targetDiscPath;
    return targetDiscPath;
}

bool DriveManager::cleanupWorkingDirectory(const QString &targetPath) {
    QString pathToDelete = targetPath.isEmpty() ? m_movieDirPath : targetPath;
    if (pathToDelete.isEmpty()) return false;

    QDir dir(pathToDelete);
    if (!dir.exists()) return true;

    // Löscht den Ordner samt aller .ts-Dateien und Unterstrukturen rekursiv
    bool success = dir.removeRecursively();
    if (success) {
        qDebug() << "[DriveManager] Arbeitsverzeichnis erfolgreich gelöscht:" << pathToDelete;
        if (pathToDelete == m_movieDirPath) {
            m_movieDirPath.clear();
        }
    } else {
        qWarning() << "[DriveManager] Konnte Arbeitsverzeichnis nicht vollständig löschen:" << pathToDelete;
    }
    return success;
}