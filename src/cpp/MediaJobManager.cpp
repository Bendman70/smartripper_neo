#include "MediaJobManager.h"
#include "DvdAnalyzer.h"
#include "./metadata/MetadataAggregator.h"
#include <QTextStream>
#include <QFile>
#include <QStandardPaths>
#include <QDateTime>
#include <QDebug>
#include <QXmlStreamWriter>
#include <QDir>
#include <QMetaProperty>
#include <QXmlStreamReader>
#include <QSet>

namespace {
class MediaJobListModel : public QAbstractListModel {
public:
    explicit MediaJobListModel(MediaJobManager *manager)
        : QAbstractListModel(manager), m_manager(manager) {}

    int rowCount(const QModelIndex &parent = QModelIndex()) const override {
        if (parent.isValid() || !m_manager) return 0;
        MediaDisc *disc = m_manager->activeDisc();
        return disc ? disc->jobs().size() : 0;
    }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override {
        if (!index.isValid() || !m_manager) return QVariant();
        MediaDisc *disc = m_manager->activeDisc();
        if (!disc) return QVariant();

        const QList<RipJob*> jobs = disc->jobs();
        if (index.row() < 0 || index.row() >= jobs.size()) return QVariant();
        const RipJob *job = jobs.at(index.row());
        if (!job) return QVariant();

        switch (role) {
        case MediaJobManager::JobStatusRole:
            if (job->isExportedToTs()) return QStringLiteral("FINISHED");
            return job->isSelectedForRip() ? QStringLiteral("READY") : QStringLiteral("IDLE");
        case MediaJobManager::JobTitleRole:
            return job->titleName().isEmpty()
                       ? QStringLiteral("Title %1 - Chain %2").arg(job->titleIndex()).arg(job->chainIndex())
                       : job->titleName();
        case MediaJobManager::JobProgressRole:
            return job->isExportedToTs() ? 100 : 0;
        default:
            return QVariant();
        }
    }

    QHash<int, QByteArray> roleNames() const override {
        return {
            {MediaJobManager::JobStatusRole, "jobStatus"},
            {MediaJobManager::JobTitleRole, "jobTitle"},
            {MediaJobManager::JobProgressRole, "jobProgress"}
        };
    }

    void refresh() {
        beginResetModel();
        endResetModel();
    }

private:
    MediaJobManager *m_manager = nullptr;
};
}

MediaJobManager::MediaJobManager(QObject *parent)
    : QAbstractListModel(parent)
{
    m_jobModel = new MediaJobListModel(this);
    connect(this, &MediaJobManager::discsChanged, m_jobModel, [this]() {
        static_cast<MediaJobListModel*>(m_jobModel)->refresh();
    });
    connect(this, &MediaJobManager::activeDiscIndexChanged, m_jobModel, [this]() {
        static_cast<MediaJobListModel*>(m_jobModel)->refresh();
    });
}

MediaJobManager::~MediaJobManager() {
    qDeleteAll(m_discs);
    m_discs.clear();
    qDeleteAll(m_episodes);
    m_episodes.clear();
}

MediaDisc* MediaJobManager::activeDisc() const {
    if (m_activeDiscIndex >= 0 && m_activeDiscIndex < m_discs.size()) {
        return m_discs.at(m_activeDiscIndex);
    }
    return nullptr;
}

void MediaJobManager::setActiveDiscIndex(int index) {
    if (m_activeDiscIndex != index && index >= -1 && index < m_discs.size()) {
        beginResetModel();
        m_activeDiscIndex = index;
        endResetModel();
        emit activeDiscIndexChanged();
        qDebug() << "[MediaJobManager] Aktive Disc gewechselt zu Index:" << index;
    }
}

MediaDisc* MediaJobManager::addDisc(int discIndex, DriveManager *driveManager) {
    // Prüfen, ob die Disc bereits existiert, um Duplikate zu vermeiden
    for (MediaDisc *disc : m_discs) {
        if (disc && disc->discIndex() == discIndex) {
            return disc;
        }
    }

    MediaDisc *newDisc = new MediaDisc(discIndex, driveManager, this);

    connect(newDisc, &MediaDisc::discDataUpdated, this, [this, newDisc]() {
        if (activeDisc() == newDisc) {
            beginResetModel();
            endResetModel();
        }
        static_cast<MediaJobListModel*>(m_jobModel)->refresh();
    });

    beginResetModel();
    m_discs.append(newDisc);

    // WICHTIG: Liste sofort nach Disc-Index sortieren (1, 2, 3, 4)
    std::sort(m_discs.begin(), m_discs.end(), [](MediaDisc *a, MediaDisc *b) {
        return a->discIndex() < b->discIndex();
    });

    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();

    qDebug() << "[MediaJobManager] Disc" << discIndex << "hinzugefügt und sortiert.";
    return newDisc;
}

void MediaJobManager::removeDisc(int index) {
    if (index < 0 || index >= m_discs.size()) return;

    beginResetModel();
    MediaDisc *removedDisc = m_discs.takeAt(index);
    removedDisc->deleteLater();

    if (m_discs.isEmpty()) {
        m_activeDiscIndex = -1;
    } else if (m_activeDiscIndex >= m_discs.size()) {
        m_activeDiscIndex = m_discs.size() - 1;
    }
    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();
}

MediaEpisodes* MediaJobManager::addEpisodes(int discIndex) {
    for (MediaEpisodes *epContainer : std::as_const(m_episodes)) {
        if (epContainer && epContainer->discNumber() == discIndex) {
            return epContainer;
        }
    }

    return addEpisodes(discIndex, 1, 1);
}

MediaEpisodes* MediaJobManager::addEpisodes(int discIndex, int sourceTitleNumber, int sourcePgcNumber) {
    if (MediaEpisodes *existing = findEpisodes(discIndex, sourceTitleNumber, sourcePgcNumber)) {
        return existing;
    }

    MediaEpisodes *newEpisodes = new MediaEpisodes(discIndex, this);
    newEpisodes->sourceTitleNumber = sourceTitleNumber;
    newEpisodes->sourcePgcNumber = sourcePgcNumber;

    connect(newEpisodes, &MediaEpisodes::episodesUpdated, this, [this]() {
        emit mediaEpisodesChanged();
        emit episodesChanged();
    });

    m_episodes.append(newEpisodes);

    std::sort(m_episodes.begin(), m_episodes.end(), [](const MediaEpisodes *a, const MediaEpisodes *b) {
        if (a->discNumber() != b->discNumber()) return a->discNumber() < b->discNumber();
        if (a->sourceTitleNumber != b->sourceTitleNumber) return a->sourceTitleNumber < b->sourceTitleNumber;
        return a->sourcePgcNumber < b->sourcePgcNumber;
    });

    emit mediaEpisodesChanged();
    emit episodesChanged();

    qDebug() << "[MediaJobManager] MediaEpisodes für Disc" << discIndex
             << "Titel" << sourceTitleNumber << "PGC" << sourcePgcNumber << "hinzugefügt und sortiert.";
    return newEpisodes;
}

MediaEpisodes* MediaJobManager::findEpisodes(int discIndex, int sourceTitleNumber, int sourcePgcNumber) const {
    for (MediaEpisodes *epContainer : m_episodes) {
        if (epContainer && epContainer->discNumber() == discIndex
            && epContainer->sourceTitleNumber == sourceTitleNumber
            && epContainer->sourcePgcNumber == sourcePgcNumber) {
            return epContainer;
        }
    }
    return nullptr;
}

void MediaJobManager::removeEpisodes(int index) {
    if (index < 0 || index >= m_episodes.size()) return;

    MediaEpisodes *removed = m_episodes.takeAt(index);
    removed->deleteLater();

    emit mediaEpisodesChanged();
    emit episodesChanged();
    qDebug() << "[MediaJobManager] MediaEpisodes bei Index" << index << "entfernt.";
}

/**
 * @brief Findet die zugehörige Episode anhand der linken Tree-Node-Indizes (Title, PGC).
 */
QVariantMap MediaJobManager::findEpisodeForNode(int titleIndex, int pgcIndex, int angleIndex) const {
    Q_UNUSED(angleIndex);
    QVariantMap result;

    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer) continue;

        if (epContainer->sourceTitleNumber == titleIndex) {
            const auto &eps = epContainer->episodes();
            for (const Episode &ep : eps) {
                if (ep.chapterIndex == pgcIndex || ep.chapterIndex == -1) {
                    result["seasonNumber"] = epContainer->seasonNumber();
                    result["seasonName"] = epContainer->seasonName();
                    result["episodeNumber"] = ep.episodeNumber;
                    result["finalFileName"] = ep.finalFileName;
                    result["discNumber"] = epContainer->discNumber();
                    return result;
                }
            }
        }
    }
    return result;
}

/**
 * @brief Findet den zugehörigen Tree-Node anhand von Disc- und Episodennummer.
 */
QVariantMap MediaJobManager::findNodeForEpisode(int discNumber, int episodeNumber) const {
    QVariantMap result;

    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer || epContainer->discNumber() != discNumber) continue;

        const auto &eps = epContainer->episodes();
        for (const Episode &ep : eps) {
            if (ep.episodeNumber == episodeNumber) {
                result["titleIndex"] = epContainer->sourceTitleNumber;
                result["pgcIndex"] = epContainer->sourcePgcNumber;
                return result;
            }
        }
    }
    return result;
}

void MediaJobManager::clearAll() {
    beginResetModel();
    qDeleteAll(m_discs);
    m_discs.clear();
    endResetModel();

    qDeleteAll(m_episodes);
    m_episodes.clear();

    m_activeDiscIndex = -1;

    emit discsChanged();
    emit mediaEpisodesChanged();
    emit episodesChanged();
    emit activeDiscIndexChanged();
}

int MediaJobManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    MediaDisc *disc = activeDisc();
    if (!disc) return 0;

    int count = 0;
    for (const RipJob *job : disc->jobs()) {
        if (job && job->isExportedToTs()) {
            count++;
        }
    }
    return count;
}

QVariant MediaJobManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) return QVariant();
    MediaDisc *disc = activeDisc();
    if (!disc) return QVariant();

    QList<RipJob*> filteredJobs;
    for (RipJob *job : disc->jobs()) {
        if (job && job->isExportedToTs()) {
            filteredJobs.append(job);
        }
    }

    if (index.row() >= filteredJobs.size()) return QVariant();

    const RipJob *job = filteredJobs.at(index.row());
    switch (role) {
    case TitleIndexRole:     return job->titleIndex();
    case TitleNameRole:      return job->titleName();
    case EstimatedSizeRole:  return job->estimatedSize();
    case SelectedForRipRole: return job->isSelectedForRip();
    case JobStatusRole:
        if (job->isExportedToTs()) return QStringLiteral("FINISHED");
        return job->isSelectedForRip() ? QStringLiteral("READY") : QStringLiteral("IDLE");
    case JobTitleRole:
        return job->titleName().isEmpty()
                   ? QStringLiteral("Title %1 - Chain %2").arg(job->titleIndex()).arg(job->chainIndex())
                   : job->titleName();
    case JobProgressRole:
        return job->isExportedToTs() ? 100 : 0;
    default:                 return QVariant();
    }
}

QHash<int, QByteArray> MediaJobManager::roleNames() const {
    return {
        {TitleIndexRole, "titleIndex"},
        {TitleNameRole, "titleName"},
        {EstimatedSizeRole, "estimatedSize"},
        {SelectedForRipRole, "selectedForRip"},
        {JobStatusRole, "jobStatus"},
        {JobTitleRole, "jobTitle"},
        {JobProgressRole, "jobProgress"}
    };
}

void MediaJobManager::setDvdName(const QString &name) {
    if (m_dvdName != name) {
        m_dvdName = name;
        emit dvdNameChanged();
    }
}

void MediaJobManager::setTargetSeason(int season) {
    if (m_targetSeason != season) {
        m_targetSeason = season;
        emit targetSeasonChanged();
        qDebug() << "[MediaJobManager] Ziel-Staffel (targetSeason) geändert zu:" << season;

        enrichAndAssignEpisodesForTargetSeason();
    }
}

/**
 * @brief Gleicht die Provider-Daten der gewählten Zielstaffel mit den Rip-Episoden ab und loggt Mismatches.
 */
void MediaJobManager::enrichAndAssignEpisodesForTargetSeason() {
    qDebug() << "[MediaJobManager] === Prüfe Episoden-Zuordnung ===";
    qDebug() << "[MediaJobManager] Ziel-Staffel (m_targetSeason):" << m_targetSeason;

    // 1. Daten aktiv aus dem zugewiesenen MetadataAggregator-Objekt abholen
    if (m_metadataAggregator) {
        MediaMetadata aggMeta = m_metadataAggregator->getAggregatedMetadata();
        if (aggMeta.episodes.isEmpty()) {
            aggMeta = m_metadataAggregator->getFinalMetadata();
        }

        if (m_metadata.title.isEmpty() && !aggMeta.title.isEmpty()) {
            m_metadata = aggMeta;
            if (m_dvdName != aggMeta.title) {
                setDvdName(aggMeta.title);
            }
        } else if (m_metadata.episodes.isEmpty() && !aggMeta.episodes.isEmpty()) {
            m_metadata.episodes = aggMeta.episodes;
        }
    }

    qDebug() << "[MediaJobManager] Gesamtzahl Episoden in m_metadata:" << m_metadata.episodes.size();

    const auto &allEpisodes = m_metadata.episodes;

    // 2. Filtere die Provider-Episoden für die gewählte Ziel-Staffel
    QList<EpisodeMetadata> targetSeasonEpisodes;
    for (const auto &ep : allEpisodes) {
        if (ep.seasonNumber == m_targetSeason) {
            targetSeasonEpisodes.append(ep);
        }
    }

    int totalProviderEps = targetSeasonEpisodes.size();

    // Wenn der Aggregator noch keine Episoden geliefert hat, abbrechen und warten
    if (totalProviderEps == 0) {
        qDebug() << "[MediaJobManager] Noch keine Provider-Episoden für Staffel" << m_targetSeason << "verfügbar. Warte auf Metadaten...";
        return;
    }

    // 3. Summiere die aktuell eingelesenen Episoden über alle bisher verarbeiteten Discs hinweg
    int totalLocalEps = 0;
    for (const MediaEpisodes *container : m_episodes) {
        if (container) {
            totalLocalEps += container->episodes().size();
        }
    }

    qDebug() << "[MediaJobManager] Lokale Episoden gesamt:" << totalLocalEps << "| Provider-Episoden nötig:" << totalProviderEps;

    // Asynchroner Wartezustand: Solange noch nicht alle Episoden aller Discs da sind, abbrechen
    if (totalLocalEps < totalProviderEps) {
        qDebug() << "[MediaJobManager] Noch nicht alle Discs eingetroffen (" << totalLocalEps << "/" << totalProviderEps << "). Warte auf restliche Discs...";
        return;
    }

    qDebug() << "[MediaJobManager] Alle Discs vollständig da! Starte sequenzielle Zuweisung über alle Discs.";

    // 4. Fortlaufender globaler Index für die lückenlose Zuordnung über alle Discs hinweg
    int globalEpisodeIndex = 0;

    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer) continue;

        epContainer->setSeasonNumber(m_targetSeason);
        auto eps = epContainer->episodes();

        for (int i = 0; i < eps.size(); ++i) {
            // Überspringe Schnipsel, Extras und deselektierte Kapitel
            if (!eps[i].selected || eps[i].episodeNumber <= 0) {
                continue;
            }

            if (globalEpisodeIndex < targetSeasonEpisodes.size()) {
                eps[i].episodeNumber = targetSeasonEpisodes[globalEpisodeIndex].episodeNumber;
                eps[i].finalFileName = targetSeasonEpisodes[globalEpisodeIndex].title;

                qDebug().nospace() << "  [Match] Disc " << epContainer->discNumber()
                                   << " | Ep-Index " << globalEpisodeIndex + 1
                                   << " -> Staffel " << m_targetSeason
                                   << ", Ep. " << eps[i].episodeNumber
                                   << " (\"" << targetSeasonEpisodes[globalEpisodeIndex].title << "\")";
                globalEpisodeIndex++;
            } else {
                qWarning().nospace() << "  [Hinweis] Lokaler Eintrag auf Disc " << epContainer->discNumber()
                << " überschreitet die Anzahl der Folgen im Provider!";
            }
        }

        epContainer->setEpisodes(eps);
    }

    emit episodesChanged();
    emit mediaEpisodesChanged();
    qDebug() << "[MediaJobManager] Finaler Episoden-Abgleich über alle Discs erfolgreich abgeschlossen.";
}

/**
 * @brief Hilfsfunktion: Schreibt alle registrierten Q_PROPERTIES eines QObjects automatisch als XML-Attribute.
 */
static void writePropertiesToXml(QXmlStreamWriter &xml, QObject *obj) {
    if (!obj) return;
    const QMetaObject *meta = obj->metaObject();
    for (int i = QObject::staticMetaObject.propertyCount(); i < meta->propertyCount(); ++i) {
        QMetaProperty prop = meta->property(i);
        if (prop.isReadable()) {
            QString name = QString::fromUtf8(prop.name());
            QString val = prop.read(obj).toString();
            xml.writeAttribute(name, val);
        }
    }
}

/**
 * @brief Hilfsfunktion: Liest XML-Attribute ein und weist sie vollautomatisch den Q_PROPERTIES eines QObjects zu.
 */
static void readPropertiesFromXml(const QXmlStreamAttributes &attrs, QObject *obj) {
    if (!obj) return;
    for (const QXmlStreamAttribute &attr : attrs) {
        obj->setProperty(attr.name().toUtf8().constData(), attr.value().toString());
    }
}

/**
 * @brief Hilfsfunktion: Schreibt alle Q_PROPERTIES eines Q_GADGET Structs automatisch in den XML-Stream.
 */
static void writeGadgetPropertiesToXml(QXmlStreamWriter &xml, const QMetaObject &meta, const void *gadgetPtr) {
    for (int i = 0; i < meta.propertyCount(); ++i) {
        QMetaProperty prop = meta.property(i);
        if (prop.isReadable()) {
            QString name = QString::fromUtf8(prop.name());
            QString val = prop.readOnGadget(gadgetPtr).toString();
            xml.writeAttribute(name, val);
        }
    }
}

/**
 * @brief Hilfsfunktion: Liest ein einzelnes Attribut für ein Q_GADGET Struct ein und setzt den Wert.
 */
static void readGadgetProperty(void *gadgetPtr, const QMetaObject &meta, const QString &name, const QString &value) {
    for (int i = 0; i < meta.propertyCount(); ++i) {
        QMetaProperty prop = meta.property(i);
        if (QString::fromUtf8(prop.name()) == name) {
            QVariant var(value);

            int typeId = prop.userType();
            if (typeId == QMetaType::Int) {
                var = value.toInt();
            } else if (typeId == QMetaType::LongLong || typeId == QMetaType::ULongLong) {
                var = value.toLongLong();
            } else if (typeId == QMetaType::Bool) {
                var = (value.compare("true", Qt::CaseInsensitive) == 0 || value == "1");
            } else {
                var.convert(prop.metaType());
            }

            prop.writeOnGadget(gadgetPtr, var);
            break;
        }
    }
}

/**
 * @brief Exportiert den gesamten Sitzungs- und Job-Baum generisch über QMetaObject-Reflexion in einen XML-String.
 */
QString MediaJobManager::exportStateToXml() const {
    QString xmlContent;
    QXmlStreamWriter xml(&xmlContent);
    xml.setAutoFormatting(true);
    xml.setAutoFormattingIndent(4);

    xml.writeStartDocument("1.0", "UTF-8");

    // Root-Element
    xml.writeStartElement("SmartripperNeoSession");
    xml.writeAttribute("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    xml.writeAttribute("dvdName", m_dvdName);
    xml.writeAttribute("activeDiscIndex", QString::number(m_activeDiscIndex));
    xml.writeAttribute("targetSeason", QString::number(m_targetSeason));

    // --- Metadaten ---
    xml.writeStartElement("Metadata");
    writeGadgetPropertiesToXml(xml, MediaMetadata::staticMetaObject, &m_metadata);
    if (!m_metadata.coverData.isEmpty()) {
        xml.writeTextElement("CoverBase64", QString::fromUtf8(m_metadata.coverData.toBase64()));
    }
    if (!m_metadata.coverArtData.isEmpty()) {
        xml.writeTextElement("CoverArtBase64", QString::fromUtf8(m_metadata.coverArtData.toBase64()));
    }

    if (!m_metadata.episodes.isEmpty()) {
        xml.writeStartElement("MetadataEpisodes");
        for (const EpisodeMetadata &episode : m_metadata.episodes) {
            xml.writeStartElement("EpisodeMetadata");
            xml.writeAttribute("seasonNumber", QString::number(episode.seasonNumber));
            xml.writeAttribute("episodeNumber", QString::number(episode.episodeNumber));
            xml.writeAttribute("title", episode.title);
            xml.writeAttribute("overview", episode.overview);

            if (!episode.chapters.isEmpty()) {
                xml.writeStartElement("ChapterList");
                for (const ChapterMetadata &chapter : episode.chapters) {
                    xml.writeStartElement("ChapterMetadata");
                    xml.writeAttribute("chapterIndex", QString::number(chapter.chapterIndex));
                    xml.writeAttribute("startTime", chapter.startTime);
                    xml.writeAttribute("name", chapter.name);
                    xml.writeEndElement();
                }
                xml.writeEndElement();
            }

            if (!episode.tracks.isEmpty()) {
                xml.writeStartElement("TrackList");
                for (const TrackMetadata &track : episode.tracks) {
                    xml.writeStartElement("TrackMetadata");
                    xml.writeAttribute("streamIndex", QString::number(track.streamIndex));
                    xml.writeAttribute("streamType", track.streamType);
                    xml.writeAttribute("language", track.language);
                    xml.writeAttribute("trackName", track.trackName);
                    xml.writeAttribute("isDefault", track.isDefault ? "true" : "false");
                    xml.writeAttribute("isForced", track.isForced ? "true" : "false");
                    xml.writeEndElement();
                }
                xml.writeEndElement();
            }

            xml.writeEndElement();
        }
        xml.writeEndElement();
    }

    if (!m_metadata.movieChapters.isEmpty()) {
        xml.writeStartElement("MovieChapters");
        for (const ChapterMetadata &chapter : m_metadata.movieChapters) {
            xml.writeStartElement("ChapterMetadata");
            xml.writeAttribute("chapterIndex", QString::number(chapter.chapterIndex));
            xml.writeAttribute("startTime", chapter.startTime);
            xml.writeAttribute("name", chapter.name);
            xml.writeEndElement();
        }
        xml.writeEndElement();
    }

    if (!m_metadata.movieTracks.isEmpty()) {
        xml.writeStartElement("MovieTracks");
        for (const TrackMetadata &track : m_metadata.movieTracks) {
            xml.writeStartElement("TrackMetadata");
            xml.writeAttribute("streamIndex", QString::number(track.streamIndex));
            xml.writeAttribute("streamType", track.streamType);
            xml.writeAttribute("language", track.language);
            xml.writeAttribute("trackName", track.trackName);
            xml.writeAttribute("isDefault", track.isDefault ? "true" : "false");
            xml.writeAttribute("isForced", track.isForced ? "true" : "false");
            xml.writeEndElement();
        }
        xml.writeEndElement();
    }

    xml.writeEndElement(); // Metadata

    // --- Discs, RipJobs & Streams ---
    xml.writeStartElement("Discs");
    for (MediaDisc *disc : m_discs) {
        if (!disc) continue;

        xml.writeStartElement("MediaDisc");
        writePropertiesToXml(xml, disc);

        xml.writeStartElement("Jobs");
        for (RipJob *job : disc->jobs()) {
            if (!job) continue;

            xml.writeStartElement("RipJob");
            writePropertiesToXml(xml, job); // Nutzt QObject-Reflexion

            // Streams
            xml.writeStartElement("Streams");
            for (const MediaStreamData *stream : job->streams()) {
                if (!stream) continue;

                xml.writeStartElement("MediaStreamData");
                writePropertiesToXml(xml, const_cast<MediaStreamData*>(stream));

                // Filterketten
                xml.writeStartElement("Filters");
                for (const QVariant &filterVar : stream->filters()) {
                    MediaFilterData fData = filterVar.value<MediaFilterData>();
                    xml.writeStartElement("FilterItem");
                    writeGadgetPropertiesToXml(xml, MediaFilterData::staticMetaObject, &fData);
                    xml.writeEndElement(); // FilterItem
                }
                xml.writeEndElement(); // Filters

                xml.writeEndElement(); // MediaStreamData
            }
            xml.writeEndElement(); // Streams

            xml.writeEndElement(); // RipJob
        }
        xml.writeEndElement(); // Jobs
        xml.writeEndElement(); // MediaDisc
    }
    xml.writeEndElement(); // Discs

    // --- MediaEpisodes ---
    xml.writeStartElement("EpisodesContainers");
    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer) continue;

        xml.writeStartElement("MediaEpisodes");
        writePropertiesToXml(xml, epContainer);

        xml.writeStartElement("EpisodeList");
        for (const Episode &ep : epContainer->episodes()) {
            xml.writeStartElement("Episode");
            writeGadgetPropertiesToXml(xml, Episode::staticMetaObject, &ep);
            xml.writeEndElement(); // Episode
        }
        xml.writeEndElement(); // EpisodeList
        xml.writeEndElement(); // MediaEpisodes
    }
    xml.writeEndElement(); // EpisodesContainers

    xml.writeEndElement(); // SmartripperNeoSession
    xml.writeEndDocument();

    return xmlContent;
}

/**
 * @brief Importiert den gesamten Sitzungs- und Job-Baum generisch über QMetaObject-Reflexion aus einem XML-String.
 */
namespace {
bool isValidSessionChild(const QString &name, const QString &parent) {
    if (name == QLatin1String("SmartripperNeoSession")) return parent.isEmpty();
    if (parent == QLatin1String("SmartripperNeoSession")) {
        return name == QLatin1String("Metadata")
            || name == QLatin1String("Discs")
            || name == QLatin1String("EpisodesContainers");
    }
    if (parent == QLatin1String("Metadata")) {
        return name == QLatin1String("CoverBase64")
            || name == QLatin1String("CoverArtBase64")
            || name == QLatin1String("MetadataEpisodes")
            || name == QLatin1String("MovieChapters")
            || name == QLatin1String("MovieTracks");
    }
    if (parent == QLatin1String("MetadataEpisodes")) {
        return name == QLatin1String("EpisodeMetadata");
    }
    if (parent == QLatin1String("EpisodeMetadata")) {
        return name == QLatin1String("ChapterList")
            || name == QLatin1String("TrackList");
    }
    if (parent == QLatin1String("ChapterList") || parent == QLatin1String("MovieChapters")) {
        return name == QLatin1String("ChapterMetadata");
    }
    if (parent == QLatin1String("TrackList") || parent == QLatin1String("MovieTracks")) {
        return name == QLatin1String("TrackMetadata");
    }
    if (parent == QLatin1String("Discs")) {
        return name == QLatin1String("MediaDisc");
    }
    if (parent == QLatin1String("MediaDisc")) {
        return name == QLatin1String("Jobs");
    }
    if (parent == QLatin1String("Jobs")) {
        return name == QLatin1String("RipJob") || name == QLatin1String("RipJobItem");
    }
    if (parent == QLatin1String("RipJob") || parent == QLatin1String("RipJobItem")) {
        return name == QLatin1String("Streams");
    }
    if (parent == QLatin1String("Streams")) {
        return name == QLatin1String("MediaStreamData");
    }
    if (parent == QLatin1String("MediaStreamData")) {
        return name == QLatin1String("Filters");
    }
    if (parent == QLatin1String("Filters")) {
        return name == QLatin1String("FilterItem");
    }
    if (parent == QLatin1String("EpisodesContainers")) {
        return name == QLatin1String("MediaEpisodes");
    }
    if (parent == QLatin1String("MediaEpisodes")) {
        return name == QLatin1String("EpisodeList");
    }
    if (parent == QLatin1String("EpisodeList")) {
        return name == QLatin1String("Episode");
    }
    return false;
}
}

bool MediaJobManager::importStateFromXml(const QString &xmlContent) {
    QXmlStreamReader xml(xmlContent);

    QObject temporaryRoot;
    QList<MediaDisc*> importedDiscs;
    QList<MediaEpisodes*> importedEpisodeContainers;
    MediaMetadata importedMetadata;
    QString importedDvdName;
    QString importedCoverArtBase64;
    QString importedCoverArtDataBase64;
    int importedActiveDiscIndex = -1;
    int importedTargetSeason = 1;

    MediaDisc *currentDisc = nullptr;
    QList<RipJob*> currentJobs;
    RipJob *currentJob = nullptr;
    MediaEpisodes *currentEpContainer = nullptr;
    QList<Episode> currentEpisodes;
    EpisodeMetadata currentMetadataEpisode;

    QStringList openElements;
    QString structuralError;
    QString coverText;
    QString coverArtText;
    bool rootSeen = false;
    bool rootClosed = false;

    auto fail = [&structuralError](const QString &message) {
        if (structuralError.isEmpty()) {
            structuralError = message;
        }
    };

    while (structuralError.isEmpty() && !xml.atEnd()) {
        const QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            const QString name = xml.name().toString();
            const QXmlStreamAttributes attrs = xml.attributes();

            if (rootClosed) {
                fail(QStringLiteral("Unerwartetes Element nach dem Wurzelelement: %1").arg(name));
                break;
            }

            if (openElements.isEmpty()) {
                if (name != QLatin1String("SmartripperNeoSession")) {
                    fail(QStringLiteral("Ungültiges Wurzelelement: %1").arg(name));
                    break;
                }
                rootSeen = true;
            } else if (!isValidSessionChild(name, openElements.last())) {
                fail(QStringLiteral("Ungültige XML-Verschachtelung: %1 in %2")
                         .arg(name, openElements.last()));
                break;
            }

            openElements.append(name);
            const QString parentElement = openElements.size() >= 2
                ? openElements.at(openElements.size() - 2) : QString();

            if (name == QLatin1String("SmartripperNeoSession")) {
                importedDvdName = attrs.value("dvdName").toString();

                if (attrs.hasAttribute("activeDiscIndex")) {
                    bool ok = false;
                    const int value = attrs.value("activeDiscIndex").toInt(&ok);
                    if (!ok) {
                        fail(QStringLiteral("Ungültiger activeDiscIndex."));
                        break;
                    }
                    importedActiveDiscIndex = value;
                }
                if (attrs.hasAttribute("targetSeason")) {
                    bool ok = false;
                    const int value = attrs.value("targetSeason").toInt(&ok);
                    if (!ok || value < 1) {
                        fail(QStringLiteral("Ungültige targetSeason."));
                        break;
                    }
                    importedTargetSeason = value;
                }
            } else if (name == QLatin1String("Metadata")) {
                for (const QXmlStreamAttribute &attr : attrs) {
                    readGadgetProperty(&importedMetadata, MediaMetadata::staticMetaObject,
                                       attr.name().toString(), attr.value().toString());
                }
            } else if (name == QLatin1String("CoverBase64")) {
                coverText.clear();
            } else if (name == QLatin1String("CoverArtBase64")) {
                coverArtText.clear();
            } else if (name == QLatin1String("EpisodeMetadata")) {
                currentMetadataEpisode = EpisodeMetadata();
                currentMetadataEpisode.seasonNumber = attrs.value("seasonNumber").toInt();
                currentMetadataEpisode.episodeNumber = attrs.value("episodeNumber").toInt();
                currentMetadataEpisode.title = attrs.value("title").toString();
                currentMetadataEpisode.overview = attrs.value("overview").toString();
            } else if (name == QLatin1String("ChapterMetadata")) {
                ChapterMetadata chapter;
                chapter.chapterIndex = attrs.value("chapterIndex").toInt();
                chapter.startTime = attrs.value("startTime").toString();
                chapter.name = attrs.value("name").toString();
                if (parentElement == QLatin1String("ChapterList")) {
                    currentMetadataEpisode.chapters.append(chapter);
                } else if (parentElement == QLatin1String("MovieChapters")) {
                    importedMetadata.movieChapters.append(chapter);
                }
            } else if (name == QLatin1String("TrackMetadata")) {
                TrackMetadata track;
                track.streamIndex = attrs.value("streamIndex").toInt();
                track.streamType = attrs.value("streamType").toString();
                track.language = attrs.value("language").toString();
                track.trackName = attrs.value("trackName").toString();
                track.isDefault = attrs.value("isDefault").toString().compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0
                    || attrs.value("isDefault").toString() == QLatin1String("1");
                track.isForced = attrs.value("isForced").toString().compare(QStringLiteral("true"), Qt::CaseInsensitive) == 0
                    || attrs.value("isForced").toString() == QLatin1String("1");
                if (parentElement == QLatin1String("TrackList")) {
                    currentMetadataEpisode.tracks.append(track);
                } else if (parentElement == QLatin1String("MovieTracks")) {
                    importedMetadata.movieTracks.append(track);
                }
            } else if (name == QLatin1String("MediaDisc")) {
                bool ok = false;
                int discIndex = attrs.value("discIndex").toInt(&ok);
                if (!attrs.hasAttribute("discIndex") && attrs.hasAttribute("index")) {
                    discIndex = attrs.value("index").toInt(&ok);
                } else if (!attrs.hasAttribute("discIndex")) {
                    ok = false;
                }
                if (!ok || discIndex < 0) {
                    fail(QStringLiteral("MediaDisc ohne gültigen discIndex."));
                    break;
                }

                currentDisc = new MediaDisc(discIndex, nullptr, &temporaryRoot);
                readPropertiesFromXml(attrs, currentDisc);
                currentDisc->setDiscIndex(discIndex);
                currentJobs.clear();
            } else if (name == QLatin1String("RipJob") || name == QLatin1String("RipJobItem")) {
                if (!currentDisc) {
                    fail(QStringLiteral("RipJob ohne umschließende MediaDisc."));
                    break;
                }

                bool titleOk = false;
                const int titleIndex = attrs.value("titleIndex").toInt(&titleOk);
                if (!attrs.hasAttribute("titleIndex") || !titleOk || titleIndex < 0) {
                    fail(QStringLiteral("RipJob ohne gültigen titleIndex."));
                    break;
                }

                bool chainOk = true;
                bool angleOk = true;
                const int chainIndex = attrs.hasAttribute("chainIndex")
                    ? attrs.value("chainIndex").toInt(&chainOk) : 1;
                const int angleIndex = attrs.hasAttribute("angleIndex")
                    ? attrs.value("angleIndex").toInt(&angleOk) : 1;
                if (!chainOk || !angleOk || chainIndex < 0 || angleIndex < 0) {
                    fail(QStringLiteral("RipJob mit ungültigen Index-Attributen."));
                    break;
                }

                RipJob *job = new RipJob(titleIndex, chainIndex, angleIndex, currentDisc);
                readPropertiesFromXml(attrs, job);
                currentJobs.append(job);
                currentJob = job;
            } else if (name == QLatin1String("MediaStreamData")) {
                if (!currentJob) {
                    fail(QStringLiteral("MediaStreamData ohne umschließenden RipJob."));
                    break;
                }
                bool indexOk = true;
                const int streamIndex = attrs.hasAttribute("streamIndex")
                    ? attrs.value("streamIndex").toInt(&indexOk) : 0;
                if (!indexOk || streamIndex < 0) {
                    fail(QStringLiteral("MediaStreamData mit ungültigem streamIndex."));
                    break;
                }
                const QString streamType = attrs.value("streamType").toString();
                auto *stream = new MediaStreamData(streamIndex, streamType, QString(), 0,
                                                   QString(), 0, currentJob);
                readPropertiesFromXml(attrs, stream);
                currentJob->addStream(stream);
            } else if (name == QLatin1String("FilterItem")) {
                if (!currentJob || currentJob->streams().isEmpty()) {
                    fail(QStringLiteral("FilterItem ohne zugeordneten Stream."));
                    break;
                }
                MediaFilterData filterData;
                for (const QXmlStreamAttribute &attr : attrs) {
                    readGadgetProperty(&filterData, MediaFilterData::staticMetaObject,
                                       attr.name().toString(), attr.value().toString());
                }
                MediaStreamData *lastStream = currentJob->streams().last();
                lastStream->addFilter(filterData.filterName, filterData.arguments);
                QVariantList filters = lastStream->filters();
                if (!filters.isEmpty()) {
                    MediaFilterData stored = filters.last().value<MediaFilterData>();
                    stored.enabled = filterData.enabled;
                    filters[filters.size() - 1] = QVariant::fromValue(stored);
                    lastStream->setFilters(filters);
                }
            } else if (name == QLatin1String("MediaEpisodes")) {
                bool ok = false;
                const int discNumber = attrs.value("discNumber").toInt(&ok);
                if (!attrs.hasAttribute("discNumber") || !ok || discNumber < 0) {
                    fail(QStringLiteral("MediaEpisodes ohne gültige discNumber."));
                    break;
                }
                currentEpContainer = new MediaEpisodes(discNumber, &temporaryRoot);
                readPropertiesFromXml(attrs, currentEpContainer);
                currentEpisodes.clear();
            } else if (name == QLatin1String("Episode")) {
                if (!currentEpContainer) {
                    fail(QStringLiteral("Episode ohne umschließenden MediaEpisodes-Container."));
                    break;
                }
                Episode episode;
                for (const QXmlStreamAttribute &attr : attrs) {
                    readGadgetProperty(&episode, Episode::staticMetaObject,
                                       attr.name().toString(), attr.value().toString());
                }
                currentEpisodes.append(episode);
            }
        } else if (token == QXmlStreamReader::Characters) {
            if (!openElements.isEmpty() && openElements.last() == QLatin1String("CoverBase64")) {
                coverText += xml.text();
            } else if (!openElements.isEmpty() && openElements.last() == QLatin1String("CoverArtBase64")) {
                coverArtText += xml.text();
            }
        } else if (token == QXmlStreamReader::EndElement) {
            const QString name = xml.name().toString();
            if (openElements.isEmpty() || openElements.last() != name) {
                fail(QStringLiteral("Unerwartetes schließendes Element: %1").arg(name));
                break;
            }

            if (name == QLatin1String("CoverBase64")) {
                importedCoverArtBase64 = coverText;
                coverText.clear();
            } else if (name == QLatin1String("CoverArtBase64")) {
                importedCoverArtDataBase64 = coverArtText;
                coverArtText.clear();
            } else if (name == QLatin1String("EpisodeMetadata")) {
                importedMetadata.episodes.append(currentMetadataEpisode);
                currentMetadataEpisode = EpisodeMetadata();
            } else if (name == QLatin1String("RipJob") || name == QLatin1String("RipJobItem")) {
                currentJob = nullptr;
            } else if (name == QLatin1String("MediaDisc")) {
                if (!currentDisc) {
                    fail(QStringLiteral("MediaDisc-Ende ohne Start."));
                    break;
                }
                currentDisc->setJobs(currentJobs);
                importedDiscs.append(currentDisc);
                currentDisc = nullptr;
                currentJobs.clear();
            } else if (name == QLatin1String("MediaEpisodes")) {
                if (!currentEpContainer) {
                    fail(QStringLiteral("MediaEpisodes-Ende ohne Start."));
                    break;
                }
                currentEpContainer->setEpisodes(currentEpisodes);
                importedEpisodeContainers.append(currentEpContainer);
                currentEpContainer = nullptr;
                currentEpisodes.clear();
            } else if (name == QLatin1String("SmartripperNeoSession")) {
                rootClosed = true;
            }

            openElements.removeLast();
        } else if (token == QXmlStreamReader::Invalid) {
            fail(xml.errorString());
        }
    }

    if (xml.hasError() && structuralError.isEmpty()) {
        structuralError = xml.errorString();
    }
    if (!rootSeen) {
        fail(QStringLiteral("XML enthält kein SmartripperNeoSession-Wurzelelement."));
    }
    if (!rootClosed || !openElements.isEmpty()) {
        fail(QStringLiteral("XML-Dokument ist unvollständig."));
    }

    if (structuralError.isEmpty()) {
        QSet<int> discIndexes;
        for (MediaDisc *disc : std::as_const(importedDiscs)) {
            if (!disc || discIndexes.contains(disc->discIndex())) {
                fail(QStringLiteral("Doppelte oder ungültige MediaDisc im XML."));
                break;
            }
            discIndexes.insert(disc->discIndex());
        }
    }

    if (!structuralError.isEmpty()) {
        qWarning() << "[MediaJobManager] XML-Import abgelehnt:" << structuralError;
        return false;
    }

    if (!importedCoverArtBase64.isEmpty()) {
        importedMetadata.coverData = QByteArray::fromBase64(importedCoverArtBase64.toUtf8());
    }
    if (!importedCoverArtDataBase64.isEmpty()) {
        importedMetadata.coverArtData = QByteArray::fromBase64(importedCoverArtDataBase64.toUtf8());
    }

    int committedActiveDiscIndex = importedActiveDiscIndex;
    if (committedActiveDiscIndex < 0 || committedActiveDiscIndex >= importedDiscs.size()) {
        committedActiveDiscIndex = importedDiscs.isEmpty() ? -1 : 0;
    }

    beginResetModel();

    qDeleteAll(m_discs);
    m_discs.clear();
    qDeleteAll(m_episodes);
    m_episodes.clear();

    m_discs = importedDiscs;
    for (MediaDisc *disc : std::as_const(m_discs)) {
        disc->setParent(this);
        connect(disc, &MediaDisc::discDataUpdated, this, [this, disc]() {
            if (activeDisc() == disc) {
                beginResetModel();
                endResetModel();
            }
        });
    }

    m_episodes = importedEpisodeContainers;
    for (MediaEpisodes *episodes : std::as_const(m_episodes)) {
        episodes->setParent(this);
        connect(episodes, &MediaEpisodes::episodesUpdated, this, [this]() {
            emit mediaEpisodesChanged();
            emit episodesChanged();
        });
    }

    m_dvdName = importedDvdName;
    m_targetSeason = importedTargetSeason;
    m_metadata = importedMetadata;
    m_activeDiscIndex = committedActiveDiscIndex;

    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();
    emit episodesChanged();
    emit mediaEpisodesChanged();
    emit metadataChanged();
    emit dvdNameChanged();
    emit targetSeasonChanged();

    qDebug() << "[MediaJobManager] Session transaktional über QObject-Reflexion importiert.";
    return true;
}

bool MediaJobManager::allJobsDone() const {
    for (const MediaDisc *disc : m_discs) {
        if (!disc) continue;

        for (const RipJob *job : disc->jobs()) {
            if (job && job->isSelectedForRip() && !job->isExportedToTs()) {
                return false;
            }
        }
    }

    return true;
}

void MediaJobManager::setMetadataAggregator(MetadataAggregator *aggregator) {
    if (m_metadataAggregator == aggregator) {
        return;
    }

    if (m_metadataAggregator) {
        disconnect(m_metadataAggregator, nullptr, this, nullptr);
    }

    m_metadataAggregator = aggregator;

    if (m_metadataAggregator) {
        connect(m_metadataAggregator, &MetadataAggregator::metadataChanged,
                this, [this]() {
                    if (m_metadataAggregator) {
                        setMetadata(m_metadataAggregator->getFinalMetadata());
                    }
                });
    }
}

void MediaJobManager::setMetadata(const MediaMetadata &metadata) {
    m_metadata = metadata;

    if (!metadata.title.isEmpty() && m_dvdName != metadata.title) {
        setDvdName(metadata.title);
    }

    for (MediaDisc *disc : std::as_const(m_discs)) {
        if (disc) {
            disc->applyMetadata(m_metadata);
        }
    }

    emit metadataChanged();
    qDebug() << "[MediaJobManager] Neue Film-/Serien-Metadaten vom Aggregator übernommen:" << metadata.title;

    enrichAndAssignEpisodesForTargetSeason();
}

/**
 * @brief Propagiert den Checkbox-Status eines linken Tree-Nodes (Rip-Job / Chain) in den JobManager.
 */
void MediaJobManager::setRipJobSelected(int discNumber, int titleIndex, int chainIndex, bool selected) {
    for (MediaDisc *disc : m_discs) {
        if (!disc || disc->discIndex() != discNumber) continue;

        bool modified = false;
        for (RipJob *job : disc->jobs()) {
            if (job && job->titleIndex() == titleIndex && job->chainIndex() == chainIndex) {
                job->setSelectedForRip(selected);
                modified = true;
            }
        }
        if (modified) {
            emit disc->discDataUpdated();
            qDebug() << "[MediaJobManager] RipJob Disc" << discNumber << "Titel" << titleIndex << "Chain" << chainIndex << "gesetzt auf:" << selected;
        }
        break;
    }
}

/**
 * @brief Propagiert den Checkbox-Status einer rechten Episode in den MediaEpisodes-Container.
 */
void MediaJobManager::setEpisodeSelectedStatus(int discNumber, int episodeNumber, bool selected) {
    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer || epContainer->discNumber() != discNumber) continue;

        epContainer->setEpisodeSelected(episodeNumber, selected);
        qDebug() << "[MediaJobManager] Episode Disc" << discNumber << "Episoden-Nr" << episodeNumber << "selektiert gesetzt auf:" << selected;
        break;
    }
}

/**
 * @brief Verarbeitet den fertigen DVD-Baum nach erfolgreichem Sektor-Rip,
 * gießt die Daten in Jobs/Episoden (inkl. Streams) und stößt den Metadaten-Abgleich an.
 */
void MediaJobManager::handleRipCompletedWithTree(bool success, const DvdDiscNode &discTree, int discIndex) {
    if (!success) {
        qWarning() << "[MediaJobManager] Rip nicht erfolgreich, überspringe Baum-Übernahme für Disc" << discIndex;
        return;
    }

    qDebug() << "[MediaJobManager] Verarbeite abgeschlossenen Rip-Baum exklusiv für Disc-Index" << discIndex << "('" << discTree.discName << "')";

    // 1. MediaDisc suchen oder anlegen
    MediaDisc *targetDisc = nullptr;
    for (MediaDisc *disc : m_discs) {
        if (disc && disc->discIndex() == discIndex) {
            targetDisc = disc;
            break;
        }
    }
    if (!targetDisc) {
        targetDisc = addDisc(discIndex, nullptr);
    }

    // 2. Alte Episoden-Container für diese spezifische Disc bereinigen
    for (int i = m_episodes.size() - 1; i >= 0; --i) {
        if (m_episodes[i] && m_episodes[i]->discNumber() == discIndex) {
            removeEpisodes(i);
        }
    }

    QList<RipJob*> jobs;

    // 3. Baum durchlaufen und RipJob-Objekte erzeugen
    for (const auto &titleNode : discTree.titles) {
        for (const auto &chainNode : titleNode.chains) {
            RipJob *job = new RipJob(titleNode.number, chainNode.number, 1, targetDisc);
            job->setTitleName(QString("Title %1 - Chain %2").arg(titleNode.number).arg(chainNode.number));
            job->setExportedToTs(chainNode.exportedToTs);
            job->setSelectedForRip(chainNode.exportedToTs);
            job->setExportPath(chainNode.exportPath);

            // Streams übernehmen
            auto *videoStream = new MediaStreamData(0, "Video", chainNode.videoStream.codec, 0, "", chainNode.videoStream.delayMs, job);
            videoStream->setTargetCodec(chainNode.videoStream.codec);
            job->addStream(videoStream);

            for (const auto &audio : chainNode.audioStreams) {
                auto *audioStream = new MediaStreamData(audio.streamId, "Audio", audio.codecName, audio.channels, audio.language, audio.delayMs, job);
                audioStream->setTargetCodec(audio.codecName);
                job->addStream(audioStream);
            }

            for (const auto &sub : chainNode.subtitleStreams) {
                auto *subStream = new MediaStreamData(sub.streamId, "Subtitle", "VOBSUB", 0, sub.language, sub.delayMs, job);
                job->addStream(subStream);
            }

            quint64 totalSectors = 0;
            if (!chainNode.angles.isEmpty() && !chainNode.hasInvalidSectorRanges) {
                totalSectors = DvdNative::totalSectorCount(chainNode.angles.first().cellSectors);
            }
            job->setEstimatedSize(static_cast<qint64>(totalSectors * DvdNative::SectorSize));

            jobs.append(job);

            if (chainNode.exportedToTs) {
                QList<Episode> chainEps = DvdAnalyzer::analyzeEpisodesForChain(discIndex, titleNode.number, chainNode);
                if (!chainEps.isEmpty()) {
                    auto *epContainer = addEpisodes(discIndex, titleNode.number, chainNode.number);
                    epContainer->sourceDiscId = discTree.discName;
                    epContainer->sourceFileName = chainNode.exportPath;
                    epContainer->setEpisodes(chainEps);
                }
            }
        }
    }

    if (targetDisc) {
        targetDisc->setJobs(jobs);
        const int newActiveIndex = m_discs.indexOf(targetDisc);
        if (newActiveIndex >= 0) {
            setActiveDiscIndex(newActiveIndex);
        }
    }

    // 4. Abgleich anstoßen
    enrichAndAssignEpisodesForTargetSeason();

    emit discsChanged();
    emit episodesChanged();
    emit mediaEpisodesChanged();
    qDebug() << "[MediaJobManager] Baum für Disc" << discIndex << "exklusiv und sauber als QObject-Struktur verarbeitet.";
}

bool MediaJobManager::canApplyManualAssignment() const {
    // 1. Zähle alle aktuell selektierten lokalen Episoden
    int selectedCount = 0;
    for (const MediaEpisodes *container : m_episodes) {
        if (!container) continue;
        for (const Episode &ep : container->episodes()) {
            if (ep.selected) {
                selectedCount++;
            }
        }
    }

    // 2. Zähle Provider-Episoden für die Zielstaffel
    int providerCount = 0;
    for (const auto &ep : m_metadata.episodes) {
        if (ep.seasonNumber == m_targetSeason) {
            providerCount++;
        }
    }

    // Button nur enablen, wenn Provider-Episoden da sind und die Anzahl exakt matcht
    return (providerCount > 0 && selectedCount == providerCount);
}

void MediaJobManager::applyManualEpisodeSelection() {
    if (!canApplyManualAssignment()) {
        qWarning() << "[MediaJobManager] Manuelle Übernahme nicht möglich: Anzahl stimmt nicht überein.";
        return;
    }

    // Provider-Episoden für die Zielstaffel filtern
    QList<EpisodeMetadata> targetSeasonEpisodes;
    for (const auto &ep : m_metadata.episodes) {
        if (ep.seasonNumber == m_targetSeason) {
            targetSeasonEpisodes.append(ep);
        }
    }

    int providerIdx = 0;
    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer) continue;

        auto eps = epContainer->episodes();
        bool modified = false;

        for (int i = 0; i < eps.size(); ++i) {
            if (eps[i].selected && providerIdx < targetSeasonEpisodes.size()) {
                eps[i].episodeNumber = targetSeasonEpisodes[providerIdx].episodeNumber;
                eps[i].finalFileName = targetSeasonEpisodes[providerIdx].title;
                providerIdx++;
                modified = true;
            }
        }

        if (modified) {
            epContainer->setEpisodes(eps);
        }
    }

    emit episodesChanged();
    emit mediaEpisodesChanged();
    qDebug() << "[MediaJobManager] Manuelle Metadaten-Übernahme erfolgreich durchgeführt.";
}

QVariantMap MediaJobManager::getPreviewInfo(int discNumber, int episodeNumber) const {
    QVariantMap info;
    info["path"] = "";
    info["startFrame"] = 0;
    info["endFrame"] = 0;

    // Finde die Episode und den zugehörigen RipJob / exportPath
    for (const MediaEpisodes *container : m_episodes) {
        if (!container || container->discNumber() != discNumber) continue;

        for (const Episode &ep : container->episodes()) {
            if (ep.episodeNumber == episodeNumber || (ep.chapterIndex >= 0)) { // Passende Episode finden
                info["startFrame"] = ep.startframe;
                info["endFrame"] = ep.endFrame;

                // Finde die Disc und den RipJob für den exportPath
                for (const MediaDisc *disc : m_discs) {
                    if (disc && disc->discIndex() == discNumber) {
                        for (const RipJob *job : disc->jobs()) {
                            if (job && job->titleIndex() == container->sourceTitleNumber) {
                                info["path"] = job->exportPath();
                                break;
                            }
                        }
                    }
                }
                return info;
            }
        }
    }
    return info;
}