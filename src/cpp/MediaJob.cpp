#include "MediaJob.h"

MediaJob::MediaJob(int titleIndex, int chainIndex, int angleIndex, const QString &title, QObject *parent)
    : QAbstractListModel(parent),
    m_titleIndex(titleIndex),
    m_chainIndex(chainIndex),
    m_angleIndex(angleIndex),
    m_title(title) {}

MediaJob::MediaJob(int titleIndex, int angleIndex, const QString &title, QObject *parent)
    : QAbstractListModel(parent),
    m_titleIndex(titleIndex),
    m_chainIndex(0),
    m_angleIndex(angleIndex),
    m_title(title) {}

MediaJob::MediaJob(int titleIndex, const QString &title, QObject *parent)
    : QAbstractListModel(parent),
    m_titleIndex(titleIndex),
    m_chainIndex(0),
    m_angleIndex(1),
    m_title(title) {}

MediaJob::MediaJob(int titleIndex, int chainIndex, int angleIndex, const QString &title, const QString &duration, QObject *parent)
    : QAbstractListModel(parent),
    m_titleIndex(titleIndex),
    m_chainIndex(chainIndex),
    m_angleIndex(angleIndex),
    m_title(title),
    m_duration(duration) {}

QString MediaJob::jobPath() const {
    return QString("%1:%2:%3").arg(m_titleIndex).arg(m_chainIndex).arg(m_angleIndex);
}

void MediaJob::setTitle(const QString &t) {
    if (m_title != t) {
        m_title = t;
        emit titleChanged();
    }
}

void MediaJob::setOutputFilename(const QString &fn) {
    if (m_outputFilename != fn) {
        m_outputFilename = fn;
        emit outputFilenameChanged();
    }
}

void MediaJob::setProgress(double p) {
    if (qAbs(m_progress - p) > 0.001) {
        m_progress = p;
        emit progressChanged();
    }
}

int MediaJob::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_streams.size();
}

QVariant MediaJob::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_streams.size()) return QVariant();

    auto stream = m_streams.at(index.row());
    switch (role) {
    case StreamIndexRole:  return stream->streamIndex();
    case StreamTypeRole:   return stream->streamType();
    case IsCheckedRole:    return stream->isChecked();
    case TargetCodecRole:  return stream->targetCodec();
    case StreamObjectRole: return QVariant::fromValue(stream);
    default: return QVariant();
    }
}

QHash<int, QByteArray> MediaJob::roleNames() const {
    return {
        {StreamIndexRole, "streamIndex"},
        {StreamTypeRole, "streamType"},
        {IsCheckedRole, "isChecked"},
        {TargetCodecRole, "targetCodec"},
        {StreamObjectRole, "streamObject"}
    };
}

void MediaJob::addStream(int index, const QString &type, const QString &codec, int channels, const QString &lang, int delay, bool isChecked) {
    beginInsertRows(QModelIndex(), m_streams.size(), m_streams.size());
    auto *stream = new MediaStreamData(index, type, codec, channels, lang, delay, this);
    stream->setIsChecked(isChecked);
    m_streams.append(stream);
    endInsertRows();
}

void MediaJob::setIsSelected(bool selected) {
    if (m_isSelected != selected) {
        m_isSelected = selected;
        emit isSelectedChanged();
    }
}

void MediaJob::setDuration(const QString &d) {
    if (m_duration != d) {
        m_duration = d;
        emit durationChanged();
    }
}

void MediaJob::setExportedToTs(bool exported) {
    if (m_exportedToTs != exported) {
        m_exportedToTs = exported;
        emit exportedToTsChanged();
    }
}