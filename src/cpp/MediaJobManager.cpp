#include "MediaJobManager.h"
#include <QTextStream>
#include <QFile>
#include <QStandardPaths>
#include <QDateTime>
#include <QDebug>
#include <QXmlStreamWriter>
#include <QDir>
#include <QMetaProperty>

MediaJobManager::MediaJobManager(QObject *parent)
    : QAbstractListModel(parent)
{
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
    MediaDisc *newDisc = new MediaDisc(discIndex, driveManager, this);

    connect(newDisc, &MediaDisc::discDataUpdated, this, [this, newDisc]() {
        if (activeDisc() == newDisc) {
            beginResetModel();
            endResetModel();
        }
    });

    beginResetModel();
    m_discs.append(newDisc);
    m_activeDiscIndex = m_discs.size() - 1;
    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();

    qDebug() << "[MediaJobManager] Disc" << discIndex << "hinzugefügt.";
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
    MediaEpisodes *newEpisodes = new MediaEpisodes(discIndex, this);

    connect(newEpisodes, &MediaEpisodes::episodesUpdated, this, [this]() {
        emit mediaEpisodesChanged();
        emit episodesChanged();
    });

    m_episodes.append(newEpisodes);
    emit mediaEpisodesChanged();
    emit episodesChanged();

    qDebug() << "[MediaJobManager] MediaEpisodes für Disc" << discIndex << "hinzugefügt.";
    return newEpisodes;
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
    for (const auto &job : disc->jobs()) {
        if (job.exportedToTs) {
            count++;
        }
    }
    return count;
}

QVariant MediaJobManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) return QVariant();
    MediaDisc *disc = activeDisc();
    if (!disc) return QVariant();

    QVector<RipJobItem> filteredJobs;
    for (const auto &job : disc->jobs()) {
        if (job.exportedToTs) {
            filteredJobs.append(job);
        }
    }

    if (index.row() >= filteredJobs.size()) return QVariant();

    const RipJobItem &job = filteredJobs.at(index.row());
    switch (role) {
    case TitleIndexRole:     return job.titleIndex;
    case TitleNameRole:      return job.titleName;
    case EstimatedSizeRole:  return job.estimatedSize;
    case SelectedForRipRole: return job.selectedForRip;
    default:                 return QVariant();
    }
}

QHash<int, QByteArray> MediaJobManager::roleNames() const {
    return {
        {TitleIndexRole, "titleIndex"},
        {TitleNameRole, "titleName"},
        {EstimatedSizeRole, "estimatedSize"},
        {SelectedForRipRole, "selectedForRip"}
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

        // Automatischen Abgleich bei Staffelauswahl-Änderung starten
        enrichAndAssignEpisodesForTargetSeason();
    }
}

/**
 * @brief Gleicht die Provider-Daten der gewählten Zielstaffel mit den Rip-Episoden ab und loggt Mismatches.
 */
void MediaJobManager::enrichAndAssignEpisodesForTargetSeason() {
    qDebug() << "[MediaJobManager] Starte Episoden-Zuordnung für Ziel-Staffel:" << m_targetSeason;

    const auto &allEpisodes = m_metadata.episodes;

    // Filtere die Provider-Episoden für die gewählte Ziel-Staffel
    QList<EpisodeMetadata> targetSeasonEpisodes;
    for (const auto &ep : allEpisodes) {
        if (ep.seasonNumber == m_targetSeason) {
            targetSeasonEpisodes.append(ep);
        }
    }

    qDebug() << "[MediaJobManager] Gefundene Provider-Episoden in Staffel" << m_targetSeason << ":" << targetSeasonEpisodes.size();

    // Durchlaufe alle MediaEpisodes-Container (Discs)
    for (MediaEpisodes *epContainer : m_episodes) {
        if (!epContainer) continue;

        // Staffelnummer am Container setzen
        epContainer->setSeasonNumber(m_targetSeason);

        auto eps = epContainer->episodes();
        qDebug() << "[MediaJobManager] Verarbeite Disc" << epContainer->discNumber() << "mit" << eps.size() << "lokalen Rip-Einträgen.";

        // LOGGING BEI ABWEICHUNGEN (MISMATCH-ERKENNUNG)
        if (eps.size() != targetSeasonEpisodes.size()) {
            qWarning() << "[MediaJobManager] ACHTUNG: Mismatched Episodenanzahl!";
            qWarning() << "[MediaJobManager] -> Der Rip auf Disc" << epContainer->discNumber()
                       << "enthält" << eps.size() << "Einträge, aber die Provider-Staffel"
                       << m_targetSeason << "hat laut fernsehserien.de genau" << targetSeasonEpisodes.size() << "Episoden!";
            qWarning() << "[MediaJobManager] -> Mögliche Ursache: Abweichendes DVD-Set (Volumes/Boxen) im Vergleich zur TV-Ausstrahlung.";
        }

        // Mappe die Provider-Titel auf die lokalen Rip-Episoden
        for (int i = 0; i < eps.size(); ++i) {
            if (i < targetSeasonEpisodes.size()) {
                eps[i].episodeNumber = targetSeasonEpisodes[i].episodeNumber;
                eps[i].finalFileName = targetSeasonEpisodes[i].title;

                qDebug().nospace() << "  [Match] Rip-Eintrag " << i+1
                                   << " -> Staffel " << m_targetSeason
                                   << ", Ep. " << eps[i].episodeNumber
                                   << " (\"" << targetSeasonEpisodes[i].title << "\")";
            } else {
                qWarning().nospace() << "  [FEHLER] Rip-Eintrag " << i+1
                                     << " hat kein Pendant mehr in der Provider-Staffel " << m_targetSeason << "!";
            }
        }

        epContainer->setEpisodes(eps);
    }

    emit episodesChanged();
    emit mediaEpisodesChanged();
    qDebug() << "[MediaJobManager] Episoden-Übernahme und Abgleich abgeschlossen.";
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

    // --- Metadaten (generisch über Gadget-Reflexion) ---
    xml.writeStartElement("Metadata");
    writeGadgetPropertiesToXml(xml, MediaMetadata::staticMetaObject, &m_metadata);
    if (!m_metadata.coverData.isEmpty()) {
        xml.writeTextElement("CoverBase64", QString::fromUtf8(m_metadata.coverData.toBase64()));
    }
    xml.writeEndElement(); // Metadata

    // --- Discs, RipJobs & Streams ---
    xml.writeStartElement("Discs");
    for (MediaDisc *disc : m_discs) {
        if (!disc) continue;

        xml.writeStartElement("MediaDisc");
        writePropertiesToXml(xml, disc);

        xml.writeStartElement("Jobs");
        for (const RipJobItem &job : disc->jobs()) {
            xml.writeStartElement("RipJobItem");
            writeGadgetPropertiesToXml(xml, RipJobItem::staticMetaObject, &job);

            // Streams (1:n Beziehung)
            xml.writeStartElement("Streams");
            for (const MediaStreamData *stream : job.streams) {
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

            xml.writeEndElement(); // RipJobItem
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
bool MediaJobManager::importStateFromXml(const QString &xmlContent) {
    QXmlStreamReader xml(xmlContent);

    clearAll();
    beginResetModel();

    MediaDisc *currentDisc = nullptr;
    QVector<RipJobItem> currentJobs;
    RipJobItem *currentJob = nullptr;

    MediaEpisodes *currentEpContainer = nullptr;
    QList<Episode> currentEpisodes;
    int importedActiveDiscIndex = -1;

    while (!xml.atEnd() && !xml.hasError()) {
        QXmlStreamReader::TokenType token = xml.readNext();

        if (token == QXmlStreamReader::StartElement) {
            QString name = xml.name().toString();
            QXmlStreamAttributes attrs = xml.attributes();

            if (name == "SmartripperNeoSession") {
                setDvdName(attrs.value("dvdName").toString());
                importedActiveDiscIndex = attrs.value("activeDiscIndex").toInt();
                if (attrs.hasAttribute("targetSeason")) {
                    setTargetSeason(attrs.value("targetSeason").toInt());
                }
            }
            else if (name == "Metadata") {
                for (const auto &attr : attrs) {
                    readGadgetProperty(&m_metadata, MediaMetadata::staticMetaObject, attr.name().toString(), attr.value().toString());
                }
            }
            else if (name == "CoverBase64") {
                QString base64Str = xml.readElementText();
                if (!base64Str.isEmpty()) {
                    m_metadata.coverData = QByteArray::fromBase64(base64Str.toUtf8());
                }
            }
            else if (name == "MediaDisc") {
                int idx = attrs.value("index").toInt();
                currentDisc = new MediaDisc(idx, nullptr, this);
                readPropertiesFromXml(attrs, currentDisc);
                currentJobs.clear();
            }
            else if (name == "RipJobItem") {
                RipJobItem job;
                for (const auto &attr : attrs) {
                    readGadgetProperty(&job, RipJobItem::staticMetaObject, attr.name().toString(), attr.value().toString());
                }
                currentJobs.append(job);
                currentJob = &currentJobs.last();
            }
            else if (name == "MediaStreamData" && currentJob) {
                int sIdx = attrs.value("streamIndex").toInt();
                QString sType = attrs.value("streamType").toString();
                auto *stream = new MediaStreamData(sIdx, sType, "", 0, "", 0, this);
                readPropertiesFromXml(attrs, stream);
                currentJob->streams.append(stream);
            }
            else if (name == "FilterItem" && currentJob && !currentJob->streams.isEmpty()) {
                MediaFilterData fData;
                for (const auto &attr : attrs) {
                    readGadgetProperty(&fData, MediaFilterData::staticMetaObject, attr.name().toString(), attr.value().toString());
                }
                MediaStreamData *lastStream = currentJob->streams.last();
                if (lastStream) {
                    lastStream->addFilter(fData.filterName, fData.arguments);
                }
            }
            else if (name == "MediaEpisodes") {
                int dNum = attrs.value("discNumber").toInt();
                currentEpContainer = new MediaEpisodes(dNum, this);
                readPropertiesFromXml(attrs, currentEpContainer);
                currentEpisodes.clear();
            }
            else if (name == "Episode") {
                Episode ep;
                for (const auto &attr : attrs) {
                    readGadgetProperty(&ep, Episode::staticMetaObject, attr.name().toString(), attr.value().toString());
                }
                currentEpisodes.append(ep);
            }
        }
        else if (token == QXmlStreamReader::EndElement) {
            QString name = xml.name().toString();

            if (name == "RipJobItem") {
                currentJob = nullptr;
            }
            else if (name == "MediaDisc" && currentDisc) {
                currentDisc->setJobs(currentJobs);
                m_discs.append(currentDisc);
                connect(currentDisc, &MediaDisc::discDataUpdated, this, [this, currentDisc]() {
                    if (activeDisc() == currentDisc) {
                        beginResetModel();
                        endResetModel();
                    }
                });
                currentDisc = nullptr;
            }
            else if (name == "MediaEpisodes" && currentEpContainer) {
                currentEpContainer->setEpisodes(currentEpisodes);
                m_episodes.append(currentEpContainer);
                connect(currentEpContainer, &MediaEpisodes::episodesUpdated, this, [this]() {
                    emit mediaEpisodesChanged();
                    emit episodesChanged();
                });
                currentEpContainer = nullptr;
            }
        }
    }

    if (importedActiveDiscIndex >= 0 && importedActiveDiscIndex < m_discs.size()) {
        m_activeDiscIndex = importedActiveDiscIndex;
    } else if (!m_discs.isEmpty()) {
        m_activeDiscIndex = 0;
    }

    endResetModel();

    if (xml.hasError()) {
        qWarning() << "[MediaJobManager] XML-Import-Fehler:" << xml.errorString();
        return false;
    }

    emit discsChanged();
    emit episodesChanged();
    emit mediaEpisodesChanged();
    emit activeDiscIndexChanged();
    emit metadataChanged();

    qDebug() << "[MediaJobManager] Session über generische QMetaObject-Reflexion erfolgreich importiert.";
    return true;
}

bool MediaJobManager::allJobsDone() const {
    if (m_discs.isEmpty()) {
        return true;
    }

    for (MediaDisc *disc : m_discs) {
        if (!disc) continue;

        const auto &jobList = disc->jobs();
        for (const auto &job : jobList) {
            if (job.selectedForRip) {
                // Offene Prüflogik...
            }
        }
    }

    return true;
}

void MediaJobManager::setMetadata(const MediaMetadata &metadata) {
    m_metadata = metadata;

    if (!metadata.title.isEmpty() && m_dvdName != metadata.title) {
        setDvdName(metadata.title);
    }

    emit metadataChanged();
    qDebug() << "[MediaJobManager] Neue Film-/Serien-Metadaten vom Aggregator übernommen:" << metadata.title;

    // Automatischen Abgleich bei neuen Metadaten anstoßen
    enrichAndAssignEpisodesForTargetSeason();
}

/**
 * @brief Propagiert den Checkbox-Status eines linken Tree-Nodes (Rip-Job / Chain) in den JobManager.
 */
void MediaJobManager::setRipJobSelected(int discNumber, int titleIndex, int chainIndex, bool selected) {
    for (MediaDisc *disc : m_discs) {
        if (!disc || disc->discIndex() != discNumber) continue;

        auto jobs = disc->jobs();
        bool modified = false;
        for (int i = 0; i < jobs.size(); ++i) {
            if (jobs[i].titleIndex == titleIndex && jobs[i].chainIndex == chainIndex) {
                jobs[i].selectedForRip = selected;
                modified = true;
            }
        }
        if (modified) {
            disc->setJobs(jobs);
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