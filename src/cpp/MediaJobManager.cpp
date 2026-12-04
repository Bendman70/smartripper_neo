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
    // Prüfen, ob für diese Disc bereits ein Container existiert
    for (MediaEpisodes *epContainer : m_episodes) {
        if (epContainer && epContainer->discNumber() == discIndex) {
            return epContainer;
        }
    }

    MediaEpisodes *newEpisodes = new MediaEpisodes(discIndex, this);

    connect(newEpisodes, &MediaEpisodes::episodesUpdated, this, [this]() {
        emit mediaEpisodesChanged();
        emit episodesChanged();
    });

    m_episodes.append(newEpisodes);

    // WICHTIG: Episoden-Container ebenfalls nach Disc-Nummer sortieren
    std::sort(m_episodes.begin(), m_episodes.end(), [](MediaEpisodes *a, MediaEpisodes *b) {
        return a->discNumber() < b->discNumber();
    });

    emit mediaEpisodesChanged();
    emit episodesChanged();

    qDebug() << "[MediaJobManager] MediaEpisodes für Disc" << discIndex << "hinzugefügt und sortiert.";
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

        if (!aggMeta.episodes.isEmpty()) {
            m_metadata = aggMeta;
            if (!aggMeta.title.isEmpty() && m_dvdName != aggMeta.title) {
                setDvdName(aggMeta.title);
            }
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
bool MediaJobManager::importStateFromXml(const QString &xmlContent) {
    QXmlStreamReader xml(xmlContent);

    clearAll();
    beginResetModel();

    MediaDisc *currentDisc = nullptr;
    QList<RipJob*> currentJobs;
    RipJob *currentJob = nullptr;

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
                int idx = attrs.value("discIndex").toInt();
                if (idx == 0 && attrs.hasAttribute("index")) {
                    idx = attrs.value("index").toInt();
                }
                currentDisc = new MediaDisc(idx, nullptr, this);
                readPropertiesFromXml(attrs, currentDisc);
                currentJobs.clear();
            }
            // Unterstützt den neuen Klassennamen RipJob und abwärtskompatibel RipJobItem
            else if (name == "RipJob" || name == "RipJobItem") {
                int tIdx = attrs.value("titleIndex").toInt();
                int cIdx = attrs.value("chainIndex").toInt();
                int aIdx = attrs.value("angleIndex").toInt();

                RipJob *job = new RipJob(tIdx, cIdx, aIdx, currentDisc);
                readPropertiesFromXml(attrs, job);
                currentJobs.append(job);
                currentJob = job;
            }
            else if (name == "MediaStreamData" && currentJob) {
                int sIdx = attrs.value("streamIndex").toInt();
                QString sType = attrs.value("streamType").toString();
                auto *stream = new MediaStreamData(sIdx, sType, "", 0, "", 0, currentJob);
                readPropertiesFromXml(attrs, stream);
                currentJob->addStream(stream);
            }
            else if (name == "FilterItem" && currentJob && !currentJob->streams().isEmpty()) {
                MediaFilterData fData;
                for (const auto &attr : attrs) {
                    readGadgetProperty(&fData, MediaFilterData::staticMetaObject, attr.name().toString(), attr.value().toString());
                }
                MediaStreamData *lastStream = currentJob->streams().last();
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

            if (name == "RipJob" || name == "RipJobItem") {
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

    // Automatischen Episoden-Abgleich nach dem Import ausführen
    enrichAndAssignEpisodesForTargetSeason();

    emit discsChanged();
    emit episodesChanged();
    emit mediaEpisodesChanged();
    emit activeDiscIndexChanged();
    emit metadataChanged();

    qDebug() << "[MediaJobManager] Session über QObject-Reflexion erfolgreich importiert.";
    return true;
}

bool MediaJobManager::allJobsDone() const {
    if (m_discs.isEmpty()) {
        return true;
    }

    for (MediaDisc *disc : m_discs) {
        if (!disc) continue;

        for (const RipJob *job : disc->jobs()) {
            if (job && job->isSelectedForRip()) {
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
            if (!chainNode.angles.isEmpty()) {
                for (const auto &cellRange : chainNode.angles.first().cellSectors) {
                    if (cellRange.firstSector != 0 || cellRange.lastSector != 0) {
                        totalSectors += (cellRange.lastSector - cellRange.firstSector + 1);
                    }
                }
            }
            job->setEstimatedSize(totalSectors * 2048);

            jobs.append(job);

            if (chainNode.exportedToTs) {
                QList<Episode> chainEps = DvdAnalyzer::analyzeEpisodesForChain(discIndex, titleNode.number, chainNode);
                if (!chainEps.isEmpty()) {
                    auto *epContainer = addEpisodes(discIndex);
                    epContainer->sourceTitleNumber = titleNode.number;
                    epContainer->sourcePgcNumber = chainNode.number;
                    epContainer->setEpisodes(chainEps);
                }
            }
        }
    }

    if (targetDisc) {
        targetDisc->setJobs(jobs);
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