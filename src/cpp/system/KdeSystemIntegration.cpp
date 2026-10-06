#include "KdeSystemIntegration.h"
#include <QProcess>
#include <QDebug>

KdeSystemIntegration::KdeSystemIntegration(QObject *parent)
    : LinuxSystemIntegration(parent) {
    suppressAutoPlay();
}

KdeSystemIntegration::~KdeSystemIntegration() {
    restoreAutoPlay();
}

bool KdeSystemIntegration::fetchCurrentSetting() {
    // Liest den aktuellen Zustand für das automatische Einbinden/Öffnen von Medien in KDE aus solidrc
    QProcess process;
    process.start("kreadconfig5", {"--file", "solidrc", "--group", "Notification", "--key", "AutomountEnabled"});
    process.waitForFinished(1000);
    m_oldAutoloadSetting = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    return !m_oldAutoloadSetting.isEmpty();
}

void KdeSystemIntegration::suppressAutoPlay() {
    if (m_oldAutoloadSetting.isEmpty()) {
        fetchCurrentSetting();
    }

    // Unterdrückt das automatische Öffnen/Aktionen für Wechselmedien unter KDE Plasma
    QProcess::execute("kwriteconfig5", {"--file", "solidrc", "--group", "Notification", "--key", "AutomountEnabled", "false"});
    qDebug() << "[SystemIntegration] KDE: Wechselmedien-Autoplay unterdrückt.";
}

void KdeSystemIntegration::restoreAutoPlay() {
    if (!m_oldAutoloadSetting.isEmpty()) {
        QProcess::execute("kwriteconfig5", {"--file", "solidrc", "--group", "Notification", "--key", "AutomountEnabled", m_oldAutoloadSetting});
        qDebug() << "[SystemIntegration] KDE: Ursprüngliche Einstellungen wiederhergestellt.";
    } else {
        // Fallback: wieder auf true setzen
        QProcess::execute("kwriteconfig5", {"--file", "solidrc", "--group", "Notification", "--key", "AutomountEnabled", "true"});
    }
}