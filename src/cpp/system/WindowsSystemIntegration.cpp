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