#include "MediaStreamData.h"

MediaStreamData::MediaStreamData(int index, const QString &type, const QString &codec, int channels, const QString &lang, int delay, QObject *parent)
    : QObject(parent), m_streamIndex(index), m_streamType(type), m_codec(codec), m_channels(channels), m_lang(lang), m_delay(delay) {}

void MediaStreamData::setFilters(const QVariantList &filters) {
    m_filters = filters;
    emit filtersChanged();
}

void MediaStreamData::setIsChecked(bool checked) {
    if (m_isChecked != checked) {
        m_isChecked = checked;
        emit isCheckedChanged();
    }
}

void MediaStreamData::setTargetCodec(const QString &codec) {
    if (m_targetCodec != codec) {
        m_targetCodec = codec;
        emit targetCodecChanged();
    }
}

void MediaStreamData::setCodec(const QString &codec) {
    if (m_codec != codec) {
        m_codec = codec;
        emit codecChanged();
    }
}

void MediaStreamData::setChannels(int channels) {
    if (m_channels != channels) {
        m_channels = channels;
        emit channelsChanged();
    }
}

void MediaStreamData::setLang(const QString &lang) {
    if (m_lang != lang) {
        m_lang = lang;
        emit langChanged();
    }
}

void MediaStreamData::setDelay(int delay) {
    if (m_delay != delay) {
        m_delay = delay;
        emit delayChanged();
    }
}

void MediaStreamData::addFilter(const QString &name, const QString &args) {
    MediaFilterData f{name, args, true};
    m_filters.append(QVariant::fromValue(f));
    emit filtersChanged();
}

void MediaStreamData::removeFilter(int index) {
    if (index >= 0 && index < m_filters.size()) {
        m_filters.removeAt(index);
        emit filtersChanged();
    }
}