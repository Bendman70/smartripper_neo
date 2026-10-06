#include "MediaJobManager.h"
#include "MediaJob.h"
#include <QTextStream>
#include <QFile>
#include <QStandardPaths>
#include <QDateTime>
#include <QDebug>
#include <QXmlStreamWriter>
#include <QDir>

MediaJobManager::MediaJobManager(QObject *parent)
    : QAbstractListModel(parent)
{
}

MediaJobManager::~MediaJobManager() {
    qDeleteAll(m_discs);
    m_discs.clear();
}

// --- Disc Management ---

MediaDisc* MediaJobManager::activeDisc() const {
    if (m_activeDiscIndex >= 0 && m_activeDiscIndex < m_discs.size()) {
        return qobject_cast<MediaDisc*>(m_discs.at(m_activeDiscIndex));
    }
    return nullptr;
}

void MediaJobManager::setActiveDiscIndex(int index) {
    if (m_activeDiscIndex != index && index >= -1 && index < m_discs.size()) {
        beginResetModel();
        m_activeDiscIndex = index;
        m_activeIndex = -1;
        endResetModel();
        emit activeDiscIndexChanged();
        emit activeJobChanged();
        qDebug() << "[MediaJobManager] Aktive Disc gewechselt zu Index:" << index;
    }
}

MediaDisc* MediaJobManager::addDisc(const QString &dvdTitle, const QString &targetPath) {
    QDir dir(targetPath);
    QString discFolderName = dir.dirName();

    MediaDisc *newDisc = new MediaDisc(discFolderName, targetPath, this);

    beginResetModel();
    m_discs.append(newDisc);
    m_activeDiscIndex = m_discs.size() - 1; // Direkt zur neuen Disc umschalten
    m_activeIndex = -1;
    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();
    emit activeJobChanged();

    qDebug() << "[MediaJobManager] Neue Disc hinzugefügt:" << discFolderName << "Pfad:" << targetPath;
    return newDisc;
}

void MediaJobManager::removeDisc(int index) {
    if (index < 0 || index >= m_discs.size()) return;

    beginResetModel();
    QObject *removedObj = m_discs.takeAt(index);
    removedObj->deleteLater();

    if (m_discs.isEmpty()) {
        m_activeDiscIndex = -1;
    } else if (m_activeDiscIndex >= m_discs.size()) {
        m_activeDiscIndex = m_discs.size() - 1;
    }
    m_activeIndex = -1;
    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();
    emit activeJobChanged();
}

void MediaJobManager::clearAll() {
    beginResetModel();
    qDeleteAll(m_discs);
    m_discs.clear();
    m_activeDiscIndex = -1;
    m_activeIndex = -1;
    endResetModel();

    emit discsChanged();
    emit activeDiscIndexChanged();
    emit activeJobChanged();
}

// --- QAbstractListModel Interface (operiert auf Jobs der aktiven Disc) ---

int MediaJobManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    MediaDisc *disc = activeDisc();
    return disc ? disc->jobs().size() : 0;
}

QVariant MediaJobManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid()) return QVariant();
    MediaDisc *disc = activeDisc();
    if (!disc || index.row() >= disc->jobs().size()) return QVariant();

    MediaJob *job = disc->jobs().at(index.row());
    switch (role) {
    case TitleIndexRole:      return job->property("titleIndex");
    case ChainIndexRole:      return job->property("chainIndex");
    case AngleIndexRole:      return job->property("angleIndex");
    case TitleRole:           return job->title();
    case OutputFilenameRole:  return job->outputFilename();
    case ProgressRole:        return job->progress();
    case JobObjectRole:       return QVariant::fromValue(job);
    default:                  return QVariant();
    }
}

QHash<int, QByteArray> MediaJobManager::roleNames() const {
    return {
        {TitleIndexRole, "titleIndex"},
        {ChainIndexRole, "chainIndex"},
        {AngleIndexRole, "angleIndex"},
        {TitleRole, "title"},
        {OutputFilenameRole, "outputFilename"},
        {ProgressRole, "progress"},
        {JobObjectRole, "jobObject"}
    };
}

// --- Job Management für die aktive Disc ---

MediaJob* MediaJobManager::activeJob() const {
    MediaDisc *disc = activeDisc();
    if (!disc) return nullptr;
    const auto &jobList = disc->jobs();
    if (m_activeIndex >= 0 && m_activeIndex < jobList.size()) {
        return jobList.at(m_activeIndex);
    }
    return nullptr;
}

void MediaJobManager::setActiveJobIndex(int index) {
    MediaDisc *disc = activeDisc();
    int size = disc ? disc->jobs().size() : 0;
    if (m_activeIndex != index && index >= -1 && index < size) {
        m_activeIndex = index;
        emit activeJobChanged();
    }
}

MediaJob* MediaJobManager::addJob(int titleIndex, int chainIndex, int angleIndex, const QString &title, const QString &duration) {
    MediaDisc *disc = activeDisc();
    if (!disc) {
        // Fallbäck: Falls noch keine Disc existiert, automatisch eine Standard-Disc anlegen[cite: 7, 8]
        disc = addDisc(m_dvdName.isEmpty() ? "Unbenannte_DVD" : m_dvdName, "");
    }

    beginInsertRows(QModelIndex(), disc->jobs().count(), disc->jobs().count());
    MediaJob* newJob = new MediaJob(titleIndex, chainIndex, angleIndex, title, duration, this);
    disc->jobs().append(newJob);
    endInsertRows();

    return newJob;
}

void MediaJobManager::setJobs(const QList<MediaJob*> &jobs) {
    MediaDisc *disc = activeDisc();
    if (!disc) {
        disc = addDisc(m_dvdName.isEmpty() ? "Unbenannte_DVD" : m_dvdName, "");
    }

    beginResetModel();
    disc->setJobs(jobs);
    m_activeIndex = disc->jobs().isEmpty() ? -1 : 0;
    endResetModel();
    emit activeJobChanged();
}

void MediaJobManager::clearJobs() {
    MediaDisc *disc = activeDisc();
    if (!disc) return;

    beginResetModel();
    qDeleteAll(disc->jobs());
    disc->jobs().clear();
    m_activeIndex = -1;
    endResetModel();
}

QList<MediaJob*> MediaJobManager::jobs() const {
    MediaDisc *disc = activeDisc();
    if (disc) {
        return disc->jobs();
    }
    return QList<MediaJob*>();
}

// --- Auswahl & Export ---

void MediaJobManager::setMovieSelection(int titleNumber, int pgcNumber, int angleNumber) {
    Q_UNUSED(pgcNumber);
    MediaDisc *disc = activeDisc();
    if (!disc) return;

    const auto &jobList = disc->jobs();
    for (int i = 0; i < jobList.size(); ++i) {
        MediaJob *job = jobList.at(i);
        if (!job) continue;

        bool match = (job->property("titleIndex").toInt() == titleNumber &&
                      job->property("angleIndex").toInt() == angleNumber);
        job->setProperty("isSelected", match);
    }
    emit dataChanged(index(0), index(rowCount() - 1), {JobObjectRole});
}

void MediaJobManager::setSeriesSelection(int titleNumber, int pgcNumber) {
    Q_UNUSED(pgcNumber);
    MediaDisc *disc = activeDisc();
    if (!disc) return;

    const auto &jobList = disc->jobs();
    for (int i = 0; i < jobList.size(); ++i) {
        MediaJob *job = jobList.at(i);
        if (!job) continue;

        bool isEpisode = (job->property("titleIndex").toInt() >= titleNumber);
        job->setProperty("isSelected", isEpisode);
    }
    emit dataChanged(index(0), index(rowCount() - 1), {JobObjectRole});
}

void MediaJobManager::setDvdName(const QString &name) {
    if (m_dvdName != name) {
        m_dvdName = name;
        emit dvdNameChanged();
    }
}

void MediaJobManager::exportModelToLog(bool writeToLog, bool saveToFile) {
    QString xmlContent;
    QXmlStreamWriter xml(&xmlContent);
    xml.setAutoFormatting(true);
    xml.setAutoFormattingIndent(4);

    xml.writeStartDocument("1.0", "UTF-8");
    xml.writeStartElement("SmartripperNeoExport");
    xml.writeAttribute("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    xml.writeAttribute("dvdName", m_dvdName);
    xml.writeAttribute("totalDiscs", QString::number(m_discs.size()));

    // --- DISC-EBENE SCHLEIFE ---
    xml.writeStartElement("Discs");
    for (int d = 0; d < m_discs.size(); ++d) {
        MediaDisc *disc = qobject_cast<MediaDisc*>(m_discs.at(d));
        if (!disc) continue;

        xml.writeStartElement("Disc");
        xml.writeAttribute("index", QString::number(d));
        xml.writeAttribute("discName", disc->discName());
        xml.writeAttribute("targetPath", disc->targetPath());
        xml.writeAttribute("jobCount", QString::number(disc->jobs().size()));

        // --- JOBS DER DISC ---
        xml.writeStartElement("Jobs");
        const auto &jobList = disc->jobs();
        for (int i = 0; i < jobList.size(); ++i) {
            MediaJob *job = jobList.at(i);
            if (!job) continue;

            xml.writeStartElement("Job");
            xml.writeAttribute("id", QString::number(i + 1));

            xml.writeStartElement("Properties");
            xml.writeTextElement("TitleIndex", QString::number(job->property("titleIndex").toInt()));
            xml.writeTextElement("ChainIndex", QString::number(job->property("chainIndex").toInt()));
            xml.writeTextElement("AngleIndex", QString::number(job->property("angleIndex").toInt()));
            xml.writeTextElement("Title", job->title());
            xml.writeTextElement("IsSelected", job->isSelected() ? "true" : "false");
            xml.writeTextElement("Duration", job->duration());
            xml.writeTextElement("OutputFilename", job->outputFilename());
            xml.writeTextElement("Progress", QString::number(job->progress()));
            xml.writeEndElement();

            // Streams Export
            xml.writeStartElement("Streams");
            auto streams = job->streams();
            for (int s = 0; s < streams.size(); ++s) {
                auto *stream = streams.at(s);
                if (!stream) continue;
                xml.writeStartElement("Stream");
                xml.writeAttribute("index", QString::number(s));
                QString type = stream->streamType();
                xml.writeTextElement("Type", type);
                if (type == "Video") {
                    xml.writeTextElement("Codec", stream->codec());
                    xml.writeTextElement("IsSelected", stream->isChecked() ? "true" : "false");
                } else if (type == "Audio") {
                    xml.writeTextElement("Codec", stream->codec());
                    xml.writeTextElement("Channels", QString::number(stream->channels()));
                    xml.writeTextElement("Lang", stream->lang());
                    xml.writeTextElement("Delay", QString::number(stream->delay()));
                    xml.writeTextElement("IsSelected", stream->isChecked() ? "true" : "false");
                } else if (type == "Untertitel") {
                    xml.writeTextElement("Lang", stream->lang());
                    xml.writeTextElement("IsSelected", stream->isChecked() ? "true" : "false");
                }
                xml.writeEndElement();
            }
            xml.writeEndElement();

            // Kapitel Export (pro Job/Disc)
            auto chapters = job->chapters();
            xml.writeStartElement("Chapters");
            xml.writeAttribute("count", QString::number(chapters.size()));
            for (ChapterItem *chap : chapters) {
                if (chap) {
                    xml.writeStartElement("Chapter");
                    xml.writeAttribute("index", QString::number(chap->index()));
                    xml.writeTextElement("StartTime", chap->startTime());
                    xml.writeTextElement("StartFrame", QString::number(chap->startFrame()));
                    xml.writeTextElement("Name", chap->name());
                    xml.writeEndElement();
                }
            }
            xml.writeEndElement(); // Chapters

            xml.writeEndElement(); // Job
        }
        xml.writeEndElement(); // Jobs
        xml.writeEndElement(); // Disc
    }
    xml.writeEndElement(); // Discs
    xml.writeEndElement(); // SmartripperNeoExport
    xml.writeEndDocument();

    if (writeToLog) {
        QStringList lines = xmlContent.split('\n');
        for (const QString &line : lines) {
            emit appendToConsole(line);
        }
    }

    if (saveToFile) {
        // XML direkt in das aktive Arbeitsverzeichnis des DriveManagers schreiben
        QString workDir = DriveManager::instance().getMovieDirPath();
        if (workDir.isEmpty()) {
            // Fallback auf Desktop, falls kein Arbeitsverzeichnis aktiv ist
            workDir = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
            qWarning() << "[MediaJobManager] Warnung: Kein Arbeitsverzeichnis aktiv. Speichere XML auf dem Desktop:" << workDir;
        } else {
            QDir().mkpath(workDir); // Sicherstellen, dass der Ordner existiert
        }

        QString safeDvdName = m_dvdName.isEmpty() ? "Projekt" : m_dvdName;
        QString filePath = workDir + "/" + safeDvdName + "_project_export.xml";

        QFile file(filePath);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&file);
            out.setEncoding(QStringConverter::Utf8);
            out << xmlContent;
            file.close();
            emit appendToConsole(QString("[INFO] XML-Projektstruktur erfolgreich gespeichert unter: %1").arg(filePath));
            qDebug() << "[MediaJobManager] XML exportiert nach:" << filePath;
        } else {
            qWarning() << "[MediaJobManager] Fehler beim Öffnen der Datei zum Schreiben:" << filePath;
        }
    }
}