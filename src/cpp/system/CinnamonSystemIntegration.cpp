#include "CinnamonSystemIntegration.h"
#include "QProcessSystemCommandRunner.h"
#include "SystemCommandRunner.h"

#include <QDebug>
#include <QProcess>

namespace {
const QString kMediaHandlingSchema = QStringLiteral("org.gnome.desktop.media-handling");
const QString kAutorunNeverKey = QStringLiteral("autorun-never");
}

CinnamonSystemIntegration::CinnamonSystemIntegration(QObject *parent)
    : CinnamonSystemIntegration(new QProcessSystemCommandRunner(), true, parent) {
}

CinnamonSystemIntegration::CinnamonSystemIntegration(SystemCommandRunner *runner,
                                                     bool takeOwnership,
                                                     QObject *parent)
    : LinuxSystemIntegration(parent)
    , m_ownedRunner(takeOwnership ? runner : nullptr)
    , m_runner(runner) {
    if (!m_runner) {
        m_ownedRunner.reset(new QProcessSystemCommandRunner());
        m_runner = m_ownedRunner.data();
    }
    suppressAutoPlay();
}

CinnamonSystemIntegration::~CinnamonSystemIntegration() {
    restoreAutoPlay();
}

void CinnamonSystemIntegration::suppressAutoPlay() {
    if (m_changed) {
        return;
    }

    QString currentValue;
    if (!m_runner->readSetting(kMediaHandlingSchema, kAutorunNeverKey, currentValue)
        || currentValue.trimmed().isEmpty()) {
        qWarning() << "[SystemIntegration] Konnte autorun-never nicht lesen; Einstellung bleibt unverändert.";
        return;
    }

    m_oldAutorunSetting = currentValue.trimmed();
    if (m_oldAutorunSetting.compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0) {
        return;
    }

    if (!m_runner->writeSetting(kMediaHandlingSchema, kAutorunNeverKey, QStringLiteral("true"))) {
        qWarning() << "[SystemIntegration] Konnte autorun-never nicht aktivieren.";
        return;
    }

    m_changed = true;
    qDebug() << "[SystemIntegration] Autoplay für Linux Mint/Cinnamon unterdrückt.";
}

void CinnamonSystemIntegration::restoreAutoPlay() {
    if (m_restoreAttempted) {
        return;
    }
    m_restoreAttempted = true;

    if (!m_changed) {
        return;
    }

    if (m_runner->writeSetting(kMediaHandlingSchema, kAutorunNeverKey, m_oldAutorunSetting)) {
        qDebug() << "[SystemIntegration] Ursprüngliches Autoplay-Verhalten wiederhergestellt.";
    } else {
        qWarning() << "[SystemIntegration] Wiederherstellung von autorun-never fehlgeschlagen.";
    }
}

bool CinnamonSystemIntegration::ejectMedium(const QString &mountPointOrDevice) {
    if (mountPointOrDevice.isEmpty()) return false;

    qDebug() << "[CinnamonSystemIntegration] Versuche Medium auszuwerfen via GIO:" << mountPointOrDevice;

    // gio mount -e handhabt sowohl Mount-Pfade (/media/...) als auch Devices (/dev/srX) sauber
    int exitCode = QProcess::execute("gio", QStringList() << "mount" << "-e" << mountPointOrDevice);
    return (exitCode == 0);
}