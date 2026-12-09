#include "MediaDisc.h"
#include <QDebug>
#include <QSet>
#include <utility>

MediaDisc::MediaDisc(int discIndex, DriveManager *driveManager, QObject *parent)
    : QObject(parent), m_discIndex(discIndex), m_driveManager(driveManager)
{
}

void MediaDisc::applyMetadata(const MediaMetadata &metadata) {
    // Da metadata nun eine Klasse mit Getter-Methoden ist:
    m_metadata = metadata;
    qDebug() << "[MediaDisc] Metadaten für Disc" << m_discIndex << "aktualisiert:" << metadata.title;
    emit discDataUpdated();
}

void MediaDisc::setJobs(const QList<RipJob*> &jobs) {
    QList<RipJob*> uniqueJobs;
    QSet<RipJob*> retained;

    uniqueJobs.reserve(jobs.size());
    for (RipJob *job : jobs) {
        if (!job || retained.contains(job)) {
            continue;
        }
        retained.insert(job);
        uniqueJobs.append(job);
    }

    QSet<RipJob*> deleted;
    for (RipJob *job : std::as_const(m_jobs)) {
        if (job && !retained.contains(job) && !deleted.contains(job)) {
            deleted.insert(job);
            delete job;
        }
    }

    m_jobs = uniqueJobs;
    emit discDataUpdated();
}