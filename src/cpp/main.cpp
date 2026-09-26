#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QProcess>
#include <QDebug>
#include "DvdReaderBackend.h"
#include "DriveManager.h"
#include "RipManager.h"
#include "SettingsManager.h" // <-- Hier eingebunden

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
        if (originalAutomountOpen) {
            qDebug() << "Stelle ursprüngliches Medien-Verhalten wieder her...";
            setMediaHandlingSetting("automount-open", true);
        }
    });

    QQmlApplicationEngine engine;

    // Backend-Objekte instanziieren und an den Kontext binden
    DriveManager driveManager;
    engine.rootContext()->setContextProperty("driveManager", &driveManager);

    DvdReaderBackend dvdReaderBackend;
    engine.rootContext()->setContextProperty("dvdReaderBackend", &dvdReaderBackend);

    RipManager ripManager;
    engine.rootContext()->setContextProperty("ripManager", &ripManager);

    SettingsManager settingsManager; // <-- Hier instanziiert
    engine.rootContext()->setContextProperty("settingsManager", &settingsManager); // <-- Hier an QML übergeben

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("Smartripper_Neo", "Main");

    return app.exec();
}