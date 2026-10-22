#include "CinnamonSystemIntegration.h"
#include <QProcess>
#include <QDebug>

CinnamonSystemIntegration::CinnamonSystemIntegration(QObject *parent)
    : LinuxSystemIntegration(parent) {
    // Beim Start direkt den Zustand sichern und unterdrücken
    suppressAutoPlay();
}

CinnamonSystemIntegration::~CinnamonSystemIntegration() {
    // Beim Beenden der App den Originalzustand wiederherstellen
    restoreAutoPlay();
}

bool CinnamonSystemIntegration::fetchCurrentSetting() {
    QProcess process;
    process.start("gsettings", {"get", "org.gnome.desktop.media-handling", "autorun-never"});
    process.waitForFinished(1000);
    m_oldAutorunSetting = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    return !m_oldAutorunSetting.isEmpty();
}

void CinnamonSystemIntegration::suppressAutoPlay() {
    // Alten Wert sichern, falls noch nicht geschehen
    if (m_oldAutorunSetting.isEmpty()) {
        fetchCurrentSetting();
    }

    // Auf true setzen, damit Mint keine Autoplay-Dialoge mehr öffnet
    QProcess::execute("gsettings", {"set", "org.gnome.desktop.media-handling", "autorun-never", "true"});
    qDebug() << "[SystemIntegration] Autoplay für Linux Mint/Cinnamon unterdrückt.";
}

void CinnamonSystemIntegration::restoreAutoPlay() {
    if (!m_oldAutorunSetting.isEmpty()) {
        // Ursprünglichen Wert (meist 'false') wiederherstellen
        QProcess::execute("gsettings", {"set", "org.gnome.desktop.media-handling", "autorun-never", m_oldAutorunSetting});
        qDebug() << "[SystemIntegration] Ursprüngliches Autoplay-Verhalten wiederhergestellt.";
    }
}

bool CinnamonSystemIntegration::ejectMedium(const QString &mountPointOrDevice) {
    if (mountPointOrDevice.isEmpty()) return false;

    qDebug() << "[CinnamonSystemIntegration] Versuche Medium auszuwerfen via GIO:" << mountPointOrDevice;

    // gio mount -e handhabt sowohl Mount-Pfade (/media/...) als auch Devices (/dev/srX) sauber
    int exitCode = QProcess::execute("gio", QStringList() << "mount" << "-e" << mountPointOrDevice);
    return (exitCode == 0);
}