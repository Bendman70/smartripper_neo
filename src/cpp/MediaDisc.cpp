#include "MediaDisc.h"
#include <QDebug>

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