#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QProcess>
#include <QDebug>
#include "Backend.h"
#include "DriveManager.h"
#include "RipManager.h"
#include "SettingsManager.h"
#include "MediaJobManager.h"
#include "WindowController.h"

bool getMediaHandlingSetting(const QString &key) {
    QProcess process;
    process.start("gsettings", {"get", "org.gnome.desktop.media-handling", key});
    process.waitForFinished();
    QString output = process.readAllStandardOutput().trimmed();
    return output == "true";
}

void setMediaHandlingSetting(const QString &key, bool enable) {
    QString val = enable ? "true" : "false";
    QProcess::execute("gsettings", {"set", "org.gnome.desktop.media-handling", key, val});
}

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);

    bool originalAutomountOpen = getMediaHandlingSetting("automount-open");
    if (originalAutomountOpen) {
        qDebug() << "Deaktiviere temporär das automatische Öffnen von Medien...";
        setMediaHandlingSetting("automount-open", false);
    }

    QObject::connect(&app, &QCoreApplication::aboutToQuit, [originalAutomountOpen]() {
        //if (originalAutomountOpen) {
        qDebug() << "Stelle ursprüngliches Medien-Verhalten wieder her...";
        //setMediaHandlingSetting("automount-open", true);
        //}
    });

    // 1. Backend-Objekte ZUERST instanziieren, damit sie länger leben als die Engine
    qmlRegisterSingletonInstance("SmartripperNeo", 1, 0, "MediaJobManager", &MediaJobManager::instance());
    qmlRegisterSingletonInstance("SmartripperNeo", 1, 0, "RipManager", &RipManager::instance());
    Backend backend;
    //RipManager ripManager;
    CodecManager codecManager;

    // 2. ERST DANACH die QML-Engine erstellen
    QQmlApplicationEngine engine;

    // 3. WindowController registrieren
    WindowController windowController;
    engine.rootContext()->setContextProperty("windowController", &windowController);

    // 4. Alle Kontext-Properties setzen
    engine.rootContext()->setContextProperty("backend", &backend);
    //engine.rootContext()->setContextProperty("ripManager", RipManager::instance());
    engine.rootContext()->setContextProperty("settingsManager", SettingsManager::instance());
    engine.rootContext()->setContextProperty("CodecManager", &codecManager);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    // 5. Haupt-QML laden
    engine.loadFromModule("Smartripper_Neo", "Main");

    return app.exec();
}