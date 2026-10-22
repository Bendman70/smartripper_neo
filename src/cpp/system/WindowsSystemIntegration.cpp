#include "WindowsSystemIntegration.h"
#include <QDebug>

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

WindowsSystemIntegration::WindowsSystemIntegration(QObject *parent)
    : SystemIntegration(parent) {
    suppressAutoPlay();
}

WindowsSystemIntegration::~WindowsSystemIntegration() {
    restoreAutoPlay();
}

void WindowsSystemIntegration::suppressAutoPlay() {
#if defined(Q_OS_WIN)
    // Verhindert, dass Windows während aktiven Prozessen in den Energiesparmodus wechselt
    // oder den Bildschirm ausschaltet (wichtig beim DVD-Auslesen).
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
    qDebug() << "[SystemIntegration] Windows: Energie- und Standby-Modi für Rip-Vorgang blockiert.";
#endif
}

void WindowsSystemIntegration::restoreAutoPlay() {
#if defined(Q_OS_WIN)
    // Gibt den System- und Displayzustand wieder frei
    SetThreadExecutionState(ES_CONTINUOUS);
    qDebug() << "[SystemIntegration] Windows: Standard-Energieeinstellungen wiederhergestellt.";
#endif
}

bool WindowsSystemIntegration::ejectMedium(const QString &mountPointOrDevice) {
#if defined(Q_OS_WIN)
    QString driveLetter = mountPointOrDevice.left(2); // z.B. "D:"
    QString command = QString("open %1 type cdaudio alias dvd wait").arg(driveLetter);

    // Einfacher MCI-Befehl zum Öffnen der Laufwerkslade unter Windows
    mciSendStringW(reinterpret_cast<LPCWSTR>(command.utf16()), nullptr, 0, nullptr);
    mciSendStringW(L"set dvd door open wait", nullptr, 0, nullptr);
    mciSendStringW(L"close dvd wait", nullptr, 0, nullptr);
    return true;
#else
    Q_UNUSED(mountPointOrDevice);
    return false;
#endif
}