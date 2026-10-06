#include "StreamManager.h"
#include "MediaJobManager.h"
#include "MediaJob.h"

StreamManager::StreamManager(QObject *parent) : QObject(parent) {
}

void StreamManager::setStreamChecked(int streamIndex, bool checked) {
    auto *activeJob = MediaJobManager::instance().activeJob();
    if (!activeJob) return;

    // Durchsuche die Streams des Jobs und aktualisiere den Status
    for (auto *item : activeJob->streams()) {
        if (item->property("streamIndex").toInt() == streamIndex) {
            qobject_cast<StreamItem*>(item)->setIsChecked(checked);
            break;
        }
    }
}

void StreamManager::setStreamCodec(int streamIndex, const QString &codecName) {
    auto *activeJob = MediaJobManager::instance().activeJob();
    if (!activeJob) return;

    for (auto *item : activeJob->streams()) {
        if (item->property("streamIndex").toInt() == streamIndex) {
            qobject_cast<StreamItem*>(item)->setTargetCodec(codecName);
            break;
        }
    }
}