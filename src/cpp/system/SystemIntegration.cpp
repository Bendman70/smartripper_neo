#include "system/SystemIntegration.h"
#include "system/CinnamonSystemIntegration.h"
// #include "system/WindowsSystemIntegration.h" // Später für Windows

SystemIntegration* SystemIntegration::createInstance(QObject *parent) {
#if defined(Q_OS_LINUX)
    // Hier könnte man per QProcess prüfen, ob Cinnamon/MATE/Gnome läuft
    // Für Linux Mint / Cinnamon instantiieren wir direkt:
    return new CinnamonSystemIntegration(parent);
#elif defined(Q_OS_WIN)
    // return new WindowsSystemIntegration(parent);
#else
    return nullptr; // Fallback
#endif
}