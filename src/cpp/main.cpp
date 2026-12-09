#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDebug>
#include "Backend.h"
#include "DriveManager.h"
#include "RipManager.h"
#include "SettingsManager.h"
#include "MediaJobManager.h"
#include "WindowController.h"
#include "CodecManager.h"
#include "TreeManager.h"
#include "system/AutomountOpenGuard.h"
#include "exceptions/SmartripperException.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    try {
        AutomountOpenGuard automountGuard;
        QObject::connect(&app, &QCoreApplication::aboutToQuit,
                         &app, [&automountGuard]() { automountGuard.restore(); });

        // 1. Backend und WindowController vor der QML-Engine erzeugen.
        // Dadurch wird die Engine bei der Rückkehr aus main() zuerst zerstört.
        Backend backend;
        WindowController windowController;

        // 2. ERST DANACH die QML-Engine erstellen
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("windowController", &windowController);

        // 3. Kontext-Properties setzen. Der CodecManager wird ausschließlich
        // über backend.codecManager bereitgestellt.
        engine.rootContext()->setContextProperty("backend", &backend);

        // Falls SettingsManager ein Singleton bleibt oder auch umgestellt wird:
        engine.rootContext()->setContextProperty("settingsManager", SettingsManager::instance());

        QObject::connect(
            &engine,
            &QQmlApplicationEngine::objectCreationFailed,
            &app,
            []() { QCoreApplication::exit(-1); },
            Qt::QueuedConnection);

        // 5. Haupt-QML laden
        engine.loadFromModule("Smartripper_Neo", "Main");

        return app.exec();
    } catch (const SmartripperException &e) {
        qCritical() << "[main]" << e.qMessage();
    } catch (const std::exception &e) {
        qCritical() << "[main] Unbehandelter Fehler:" << e.what();
    } catch (...) {
        qCritical() << "[main] Unbekannter unbehandelter Fehler.";
    }

    return 1;
}