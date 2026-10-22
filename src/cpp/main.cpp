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
#include "CodecManager.h"
#include "MediaJobManager.h"
#include "TreeManager.h"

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
        qDebug() << "Stelle ursprüngliches Medien-Verhalten wieder her...";
    });

    // 1. Backend-Objekt ZUERST instanziieren (hält nun DriveManager & Co. als Instanzen)
    Backend backend;
    CodecManager codecManager;

    // 2. ERST DANACH die QML-Engine erstellen
    QQmlApplicationEngine engine;

    // 3. WindowController registrieren
    WindowController windowController;
    engine.rootContext()->setContextProperty("windowController", &windowController);

    // 4. Kontext-Properties setzen (Zugriff auf Manager erfolgt nun über backend.driveManager etc.)
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.rootContext()->setContextProperty("CodecManager", &codecManager);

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
}