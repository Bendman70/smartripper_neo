#include "system/SystemIntegration.h"
#include "system/CinnamonSystemIntegration.h"
// #include "system/WindowsSystemIntegration.h" // Später für Windows

// Statischer Zeiger auf die Singleton-Instanz
static SystemIntegration* s_instance = nullptr;

SystemIntegration::SystemIntegration(QObject *parent)
    : QObject(parent) {
}

SystemIntegration* SystemIntegration::instance() {
    return s_instance;
}

SystemIntegration* SystemIntegration::createInstance(QObject *parent) {
    if (s_instance) {
        return s_instance; // Verhindert mehrfache Instanziierung
    }

#if defined(Q_OS_LINUX)
    s_instance = new CinnamonSystemIntegration(parent);
    return s_instance;
#elif defined(Q_OS_WIN)
    // s_instance = new WindowsSystemIntegration(parent);
    // return s_instance;
#else
    Q_UNUSED(parent);
    return nullptr; // Fallback
#endif
}