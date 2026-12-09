#include "DriveManager.h"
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
#include <QStorageInfo>
#include <QFileInfo>
#include <QThread>

#include "./system/SystemIntegration.h"
#elif defined(Q_OS_WIN)
#endif

DriveManager::DriveManager(const QString &devicePath, QObject *parent)
    : QObject(parent), m_physicalDevicePath(devicePath) {
    m_dvdReader = new DvdReader(this);

    // Verbindung auf den neuen Baum umgestellt
    connect(m_dvdReader, &DvdReader::discTreeReady, this, [this](const QString &discName) {
        const DvdDiscNode &discTree = m_dvdReader->getDiscTree();
        if (!discName.isEmpty() && !discTree.titles.isEmpty()) {
            m_readyToRumble = true;
            m_parseAttempted = true;
            runAnalysis(discTree); // Analyse auf Basis des neuen Baums
            detectIndexFromTitle(discName);
            qDebug() << qPrintable(tr("[DriveManager] DVD erfolgreich geparst & analysiert. Titel: '%1', Typ: %2, Index: %3").arg(discName).arg(m_seriesType).arg(m_discIndex));
        } else {
            m_readyToRumble = false;
            m_parseAttempted = true;
            setDiscIndex(-1);
            qDebug() << qPrintable(tr("[DriveManager] Medium enthält keine gültige DVD-Struktur."));
        }
        emit dvdParsed(discName);
        emit mediaChanged();
    });

    resetDriveHardware();

#if defined(Q_OS_LINUX)
    QTimer::singleShot(50, this, [this]() {
        int initFd = open(m_physicalDevicePath.toUtf8().constData(), O_RDONLY | O_NONBLOCK);
        if (initFd >= 0) {
            int status = ioctl(initFd, CDROM_DRIVE_STATUS, CDSL_CURRENT);
            close(initFd);
            if (status == CDS_DISC_OK) {
                m_parseAttempted = true;
                reloadDvd();
            }
        }
    });
#else
    QTimer::singleShot(50, this, [this]() {
        m_lastMountPoint = getSystemMountPoint();
        if (!m_lastMountPoint.isEmpty()) {
            m_parseAttempted = true;
            reloadDvd();
        }
    });
#endif

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(3000);
    connect(m_pollTimer, &QTimer::timeout, this, [this]() {
        bool discPresent = false;
        QString devPath = getPhysicalDrivePath();

#if defined(Q_OS_LINUX)
        int fd = open(devPath.toUtf8().constData(), O_RDONLY | O_NONBLOCK);
        if (fd >= 0) {
            int status = ioctl(fd, CDROM_DRIVE_STATUS, CDSL_CURRENT);
            close(fd);
            if (status == CDS_DISC_OK) discPresent = true;
        }
#else
        QString currentMount = getSystemMountPoint();
        discPresent = !currentMount.isEmpty();
        if (currentMount != m_lastMountPoint) m_lastMountPoint = currentMount;
#endif

        if (discPresent && !m_parseAttempted) {
            m_parseAttempted = true;
            reloadDvd();
        } else if (!discPresent && (m_readyToRumble || m_parseAttempted)) {
            resetDriveHardware();
            m_parseAttempted = false;
            emit mediaChanged();
        }
    });
    m_pollTimer->start();
}

DvdDiscNode DriveManager::snapshotDiscTree() const {
    return m_dvdReader ? m_dvdReader->snapshotDiscTree() : DvdDiscNode();
}

void DriveManager::runAnalysis(const DvdDiscNode &discTree) {
    if (discTree.titles.isEmpty()) return;

    m_detectedMode = DvdAnalyzer::determineOperationMode(discTree);
    m_seriesType = 0;
    m_targetFeatures.clear();

    if (m_detectedMode == DvdAnalyzer::ModeSeries) {
        auto eps = DvdAnalyzer::findAllSeriesEpisodes(discTree);
        if (!eps.isEmpty()) {
            m_seriesType = 1; // Typ 1: Standard-Serie (separate Episoden-Chains)
            m_targetFeatures = eps;
            qDebug() << qPrintable(tr("[DriveManager] Analyse-Ergebnis: Typ-1-Serie (Episoden: %1)").arg(eps.size()));
        } else {
            bool isChapterSeries = false;
            for (const auto &title : discTree.titles) {
                if (DvdAnalyzer::isEpisodicChapterStream(title)) {
                    isChapterSeries = true;
                    break;
                }
            }
            if (isChapterSeries) {
                m_seriesType = 2; // Typ 2: Kapitelbasiert
                m_targetFeatures.append(DvdAnalyzer::findBestMainFeature(discTree));
                qDebug() << qPrintable(tr("[DriveManager] Analyse-Ergebnis: Typ-2-Serie (kapitelbasiert)"));
            } else {
                m_seriesType = 0;
                m_targetFeatures.append(DvdAnalyzer::findBestMainFeature(discTree));
            }
        }
    } else {
        m_seriesType = 0; // Spielfilm
        m_targetFeatures.append(DvdAnalyzer::findBestMainFeature(discTree));
        qDebug() << qPrintable(tr("[DriveManager] Analyse-Ergebnis: Spielfilm"));
    }
}

void DriveManager::setDiscIndex(int index) {
    if (m_discIndex != index) {
        m_discIndex = index;
        emit discIndexChanged();
        emit mediaChanged();
    }
}

void DriveManager::detectIndexFromTitle(const QString &title) {
    if (title.isEmpty()) {
        setDiscIndex(-1);
        return;
    }
    QRegularExpression rx("(?:vol\\.?|volume|disc|disk|staffel|season|dvd)\\s*([0-9]+)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch match = rx.match(title);
    if (match.hasMatch()) {
        bool ok = false;
        int extracted = match.captured(1).toInt(&ok);
        if (ok) {
            setDiscIndex(extracted);
            return;
        }
    }
    setDiscIndex(-1);
}

bool DriveManager::ejectDisk() {
    QString mountPoint = getSystemMountPoint();
    QString targetToEject = !mountPoint.isEmpty() ? mountPoint : m_physicalDevicePath;
    if (targetToEject.isEmpty()) targetToEject = getPhysicalDrivePath();

    m_readyToRumble = false;
    setDiscIndex(-1);

    bool success = false;
    if (SystemIntegration::instance()) {
        success = SystemIntegration::instance()->ejectMedium(targetToEject);
    } else {
#if defined(Q_OS_LINUX)
        success = (QProcess::execute("gio", QStringList() << "mount" << "-e" << targetToEject) == 0);
#else
        success = true;
#endif
    }
    emit mediaChanged();
    return success;
}

void DriveManager::reloadDvd() {
    m_readyToRumble = false;
    m_parseAttempted = true;
    setDiscIndex(-1);

    if (m_dvdReader) {
        QString targetPath = dvdPath();
        if (!targetPath.isEmpty()) {
            m_dvdReader->openAndParseDvd(targetPath);
        }
    }
    emit mediaChanged();
}

QString DriveManager::getSystemMountPoint(const QString &devicePath) const {
    QString targetDevice = devicePath.isEmpty() ? m_physicalDevicePath : devicePath;
    if (targetDevice.isEmpty()) return QString();

    QFileInfo targetInfo(targetDevice);
    QString canonicalTarget = targetInfo.canonicalFilePath();
    if (canonicalTarget.isEmpty()) canonicalTarget = targetDevice;

    for (int attempt = 0; attempt < 3; ++attempt) {
        for (const QStorageInfo &storage : QStorageInfo::mountedVolumes()) {
            if (!storage.isValid() || !storage.isReady()) continue;
            QString storageDevice = storage.device();
            QFileInfo storageInfo(storageDevice);
            QString canonicalStorage = storageInfo.canonicalFilePath();
            if (canonicalStorage.isEmpty()) canonicalStorage = storageDevice;

            if (storageDevice == targetDevice || canonicalStorage == canonicalTarget ||
                storageDevice == canonicalTarget || canonicalStorage == targetDevice) {
                return storage.rootPath();
            }
        }
        if (attempt < 2) QThread::msleep(150);
    }
    return QString();
}

QString DriveManager::getPhysicalDrivePath() const {
    if (!m_physicalDevicePath.isEmpty()) return m_physicalDevicePath;
#if defined(Q_OS_LINUX)
    QString mountPoint = getSystemMountPoint();
    if (mountPoint.isEmpty()) return "/dev/sr0";

    QProcess process;
    process.start("findmnt", QStringList() << "-n" << "-o" << "SOURCE" << mountPoint);
    process.waitForFinished(300);

    QString device = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    if (!device.isEmpty() && device.startsWith("/dev/")) return device;
#endif
    return "/dev/sr0";
}

void DriveManager::setPhysicalDevicePath(const QString &path) {
    if (m_physicalDevicePath != path) {
        m_physicalDevicePath = path;
        emit mediaChanged();
    }
}

QString DriveManager::dvdPath() const {
    QString physicalDev = getPhysicalDrivePath();
    if (!physicalDev.isEmpty()) return physicalDev;
    return getSystemMountPoint();
}

void DriveManager::resetDriveHardware() {
    m_readyToRumble = false;
    setDiscIndex(-1);
}