#include "StreamManager.h"

StreamManager::StreamManager(QObject *parent) : QAbstractListModel(parent) {}

int StreamManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_streams.size();
}

QVariant StreamManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_streams.size()) return QVariant();

    auto *stream = m_streams.at(index.row());
    if (!stream) return QVariant();

    switch (role) {
    case StreamIndexRole:  return stream->streamIndex();
    case StreamTypeRole:   return stream->streamType();
    case TypeRole:         return stream->streamType();
    case IsCheckedRole:    return stream->isChecked();
    case TargetCodecRole:  return stream->targetCodec();
    case CodecRole:        return stream->codec();
    case ChannelsRole:     return stream->channels();
    case LangRole:         return stream->lang();
    case DelayRole:        return stream->delay();
    case FiltersRole:      return stream->filters();
    case StreamObjectRole: return QVariant::fromValue(stream);
    default:               return QVariant();
    }
}

QHash<int, QByteArray> StreamManager::roleNames() const {
    return {
        {StreamIndexRole, "streamIndex"},
        {StreamTypeRole, "streamType"},
        {TypeRole, "type"},
        {IsCheckedRole, "isChecked"},
        {TargetCodecRole, "targetCodec"},
        {CodecRole, "codec"},
        {ChannelsRole, "channels"},
        {LangRole, "lang"},
        {DelayRole, "delay"},
        {FiltersRole, "filters"},
        {StreamObjectRole, "streamObject"}
    };
}

void StreamManager::setStreams(const QVector<MediaStreamData*> &streams) {
    beginResetModel();
    m_streams = streams;
    m_activeStreamIndex = m_streams.isEmpty() ? -1 : 0;
    endResetModel();
    emit activeStreamIndexChanged();
}

void StreamManager::clearStreams() {
    beginResetModel();
    m_streams.clear();
    m_activeStreamIndex = -1;
    endResetModel();
    emit activeStreamIndexChanged();
}

void StreamManager::setActiveStreamIndex(int index) {
    if (m_activeStreamIndex != index && index >= -1 && index < m_streams.size()) {
        m_activeStreamIndex = index;
        emit activeStreamIndexChanged();
    }
}

MediaStreamData* StreamManager::getStream(int index) const {
    if (index >= 0 && index < m_streams.size()) {
        return m_streams.at(index);
    }
    return nullptr;
}

void StreamManager::setStreamChecked(int streamIndex, bool checked) {
    auto *stream = getStream(streamIndex);
    if (stream) {
        stream->setIsChecked(checked);
    }
}

void StreamManager::setStreamCodec(int streamIndex, const QString &codecName) {
    auto *stream = getStream(streamIndex);
    if (stream) {
        stream->setTargetCodec(codecName);
    }
}