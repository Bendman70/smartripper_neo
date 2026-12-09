#include "StreamManager.h"
#include "LanguageUtils.h"

#include <utility>

StreamManager::StreamManager(QObject *parent) : QAbstractListModel(parent) {}

int StreamManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_streams.size();
}

QVariant StreamManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_streams.size()) return QVariant();

    auto *stream = m_streams.at(index.row()).data();
    if (!stream) return QVariant();

    switch (role) {
    case StreamIndexRole:  return stream->streamIndex();
    case StreamTypeRole:   return stream->streamType();
    case TypeRole:         return stream->streamType();
    case IsCheckedRole:    return stream->isChecked();
    case IsSelectedRole:   return stream->isChecked();
    case TargetCodecRole:  return stream->targetCodec();
    case CodecRole:        return stream->codec();
    case ChannelsRole:     return stream->channels();
    case LangRole:         return stream->lang();
    case LangNameRole:     return LanguageUtils::getLanguageName(stream->lang());
    case DelayRole:        return stream->delay();
    case FiltersRole:      return stream->filters();
    case StreamObjectRole: return QVariant::fromValue(stream);
    case StreamIdRole:     return QString::number(stream->streamIndex());
    case Details1Role:     return stream->codec();
    case Details2Role:     return stream->channels() > 0 ? QStringLiteral("%1 ch").arg(stream->channels()) : QString();
    case Details3Role:     return stream->delay() != 0 ? QStringLiteral("%1 ms").arg(stream->delay()) : QString();
    case CodecSummaryRole: return stream->targetCodec().isEmpty() ? stream->codec() : stream->targetCodec();
    default:               return QVariant();
    }
}

bool StreamManager::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_streams.size()) return false;

    MediaStreamData *stream = m_streams.at(index.row()).data();
    if (!stream) return false;

    QList<int> changedRoles;
    switch (role) {
    case Qt::EditRole:
    case IsCheckedRole:
    case IsSelectedRole:
        if (stream->isChecked() != value.toBool()) {
            stream->setIsChecked(value.toBool());
            changedRoles << IsCheckedRole << IsSelectedRole;
        }
        break;
    case TargetCodecRole:
        if (stream->targetCodec() != value.toString()) {
            stream->setTargetCodec(value.toString());
            changedRoles << TargetCodecRole << CodecSummaryRole;
        }
        break;
    case CodecRole:
        if (stream->codec() != value.toString()) {
            stream->setCodec(value.toString());
            changedRoles << CodecRole << Details1Role << CodecSummaryRole;
        }
        break;
    case ChannelsRole:
        if (stream->channels() != value.toInt()) {
            stream->setChannels(value.toInt());
            changedRoles << ChannelsRole << Details2Role;
        }
        break;
    case LangRole:
        if (stream->lang() != value.toString()) {
            stream->setLang(value.toString());
            changedRoles << LangRole << LangNameRole;
        }
        break;
    case DelayRole:
        if (stream->delay() != value.toInt()) {
            stream->setDelay(value.toInt());
            changedRoles << DelayRole << Details3Role;
        }
        break;
    default:
        return false;
    }

    if (!changedRoles.isEmpty()) {
        emit dataChanged(index, index, changedRoles);
        return true;
    }
    return false;
}

QHash<int, QByteArray> StreamManager::roleNames() const {
    return {
        {StreamIndexRole, "streamIndex"},
        {StreamTypeRole, "streamType"},
        {TypeRole, "type"},
        {IsCheckedRole, "isChecked"},
        {IsSelectedRole, "isSelected"},
        {TargetCodecRole, "targetCodec"},
        {CodecRole, "codec"},
        {ChannelsRole, "channels"},
        {LangRole, "lang"},
        {LangNameRole, "langName"},
        {DelayRole, "delay"},
        {FiltersRole, "filters"},
        {StreamObjectRole, "streamObject"},
        {StreamIdRole, "streamId"},
        {Details1Role, "details1"},
        {Details2Role, "details2"},
        {Details3Role, "details3"},
        {CodecSummaryRole, "codecSummary"}
    };
}

void StreamManager::setStreams(const QVector<MediaStreamData*> &streams) {
    beginResetModel();
    for (const QPointer<MediaStreamData> &stream : std::as_const(m_streams)) {
        if (stream) {
            disconnect(stream.data(), nullptr, this, nullptr);
        }
    }
    m_streams.clear();
    m_streams.reserve(streams.size());
    for (MediaStreamData *stream : streams) {
        m_streams.append(QPointer<MediaStreamData>(stream));
    }
    m_activeStreamIndex = m_streams.isEmpty() ? -1 : 0;

    for (const QPointer<MediaStreamData> &stream : std::as_const(m_streams)) {
        if (!stream) continue;
        auto notify = [this, stream]() {
            const int row = m_streams.indexOf(stream);
            if (row >= 0) {
                const QModelIndex idx = index(row, 0);
                emit dataChanged(idx, idx);
            }
        };
        connect(stream.data(), &MediaStreamData::isCheckedChanged, this, notify);
        connect(stream.data(), &MediaStreamData::targetCodecChanged, this, notify);
        connect(stream.data(), &MediaStreamData::codecChanged, this, notify);
        connect(stream.data(), &MediaStreamData::channelsChanged, this, notify);
        connect(stream.data(), &MediaStreamData::langChanged, this, notify);
        connect(stream.data(), &MediaStreamData::delayChanged, this, notify);
        connect(stream.data(), &MediaStreamData::filtersChanged, this, notify);
    }

    endResetModel();
    emit activeStreamIndexChanged();
}

void StreamManager::clearStreams() {
    setStreams({});
}

void StreamManager::setActiveStreamIndex(int index) {
    if (m_activeStreamIndex != index && index >= -1 && index < m_streams.size()) {
        m_activeStreamIndex = index;
        emit activeStreamIndexChanged();
    }
}

MediaStreamData* StreamManager::getStream(int index) const {
    if (index >= 0 && index < m_streams.size()) {
        return m_streams.at(index).data();
    }
    return nullptr;
}

void StreamManager::setStreamChecked(int streamIndex, bool checked) {
    setData(index(streamIndex, 0), checked, IsCheckedRole);
}

void StreamManager::setStreamCodec(int streamIndex, const QString &codecName) {
    setData(index(streamIndex, 0), codecName, TargetCodecRole);
}