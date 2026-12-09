#include "system/SystemIntegration.h"
#include "system/CinnamonSystemIntegration.h"
// #include "system/WindowsSystemIntegration.h" // Später für Windows

// Statischer Zeiger auf die Singleton-Instanz
static SystemIntegration* s_instance = nullptr;

#ifdef SMARTRIPPER_TESTING
static SystemIntegration::TestInstanceFactory s_testInstanceFactory = nullptr;

void SystemIntegration::setTestInstanceFactory(TestInstanceFactory factory) {
    s_testInstanceFactory = factory;
}
#endif

SystemIntegration::SystemIntegration(QObject *parent)
    : QObject(parent) {
}

SystemIntegration::~SystemIntegration() {
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

SystemIntegration* SystemIntegration::instance() {
    return s_instance;
}

SystemIntegration* SystemIntegration::createInstance(QObject *parent) {
    if (s_instance) {
        return s_instance; // Verhindert mehrfache Instanziierung
    }

#ifdef SMARTRIPPER_TESTING
    if (s_testInstanceFactory) {
        s_instance = s_testInstanceFactory(parent);
        return s_instance;
    }
#endif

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