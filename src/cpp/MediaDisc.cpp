#include "MediaDisc.h"
#include "DvdReader.h"
#include <QDebug>

MediaDisc::MediaDisc(int discIndex, DriveManager *driveManager, QObject *parent)
    : QObject(parent), m_discIndex(discIndex), m_driveManager(driveManager)
{
    if (m_driveManager) {
        // Korrekte Verbindung über den DriveManager (je nach Signal-Signatur)
        connect(m_driveManager, &DriveManager::dvdParsed,
                this, &MediaDisc::onDvdParsed);
    }
}

void MediaDisc::onDvdParsed(const QString &title, const QVector<TitleItem> &titles) {
    m_discTitle = title;
    m_jobs.clear();

    qDebug() << "[MediaDisc] Disc" << m_discIndex << "hat IFO-Daten empfangen. Titel:" << title;

    int globalStreamIndex = 0;

    for (const auto &item : titles) {
        for (const auto &pgcItem : item.pgcs) {
            for (const auto &angleItem : pgcItem.angles) {
                RipJobItem job;
                job.titleIndex = item.titleNumber;
                job.chainIndex = pgcItem.pgcNumber;
                job.angleIndex = angleItem.angleNumber;
                job.titleName = QString("Titel %1 -> Chain %2 -> Angle %3")
                                    .arg(item.titleNumber)
                                    .arg(pgcItem.pgcNumber)
                                    .arg(angleItem.angleNumber);
                job.estimatedSize = 0;
                job.selectedForRip = false;

                // ==========================================================
                // URZUSTAND DER STREAMS AUS DER IFO ÜBERNEHMEN
                // ==========================================================
                globalStreamIndex = 0;

                // 1. Videospur hinzufügen (MediaStreamData(int index, QString type, QString codec, int channels, QString lang, int delay, QObject* parent))
                auto *videoStream = new MediaStreamData(globalStreamIndex++, "video", "mpeg2video", 0, "und", 0, this);
                job.streams.append(videoStream);

                // 2. Audio-Spuren aus der IFO übernehmen
                for (const auto &audioInfo : angleItem.audioStreams) {
                    QString langCode = QString::fromLatin1(audioInfo.languageCode, 2).trimmed();
                    if (langCode.isEmpty()) langCode = "en";

                    QString codecName = (audioInfo.audioFormat == 0) ? "ac3" : "unknown";

                    auto *audioStream = new MediaStreamData(
                        globalStreamIndex++,
                        "audio",
                        codecName,
                        audioInfo.channels,
                        langCode,
                        0,
                        this
                        );
                    job.streams.append(audioStream);
                }

                // 3. Untertitel-Spuren aus der IFO übernehmen
                for (const auto &subInfo : angleItem.subtitleStreams) {
                    QString langCode = QString::fromLatin1(subInfo.languageCode, 2).trimmed();
                    if (langCode.isEmpty()) langCode = "en";

                    auto *subStream = new MediaStreamData(
                        globalStreamIndex++,
                        "subtitle",
                        "dvd_subtitle",
                        0,
                        langCode,
                        0,
                        this
                        );
                    job.streams.append(subStream);
                }
                // ==========================================================

                m_jobs.append(job);
            }
        }
    }

    qDebug() << "[MediaDisc] Vollständige Jobs und Stream-Daten generiert. Total Jobs:" << m_jobs.size();
    emit discDataUpdated();
}

void MediaDisc::applyMetadata(const MediaMetadata &metadata) {
    // Da metadata nun eine Klasse mit Getter-Methoden ist:
    m_metadata = metadata;
    qDebug() << "[MediaDisc] Metadaten für Disc" << m_discIndex << "aktualisiert:" << metadata.title;
    emit discDataUpdated();
}