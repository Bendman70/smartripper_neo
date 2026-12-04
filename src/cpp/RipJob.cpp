#include "RipJob.h"

RipJob::RipJob(int titleIdx, int chainIdx, int angleIdx, QObject *parent)
    : QObject(parent),
    m_titleIndex(titleIdx),
    m_chainIndex(chainIdx),
    m_angleIndex(angleIdx)
{
}

RipJob::~RipJob() {
    qDeleteAll(m_streams);
    m_streams.clear();
}

void RipJob::setTitleIndex(int idx) {
    if (m_titleIndex != idx) {
        m_titleIndex = idx;
        emit titleIndexChanged();
    }
}

void RipJob::setChainIndex(int idx) {
    if (m_chainIndex != idx) {
        m_chainIndex = idx;
        emit chainIndexChanged();
    }
}

void RipJob::setAngleIndex(int idx) {
    if (m_angleIndex != idx) {
        m_angleIndex = idx;
        emit angleIndexChanged();
    }
}

void RipJob::setTitleName(const QString &name) {
    if (m_titleName != name) {
        m_titleName = name;
        emit titleNameChanged();
    }
}

void RipJob::setEstimatedSize(qint64 size) {
    if (m_estimatedSize != size) {
        m_estimatedSize = size;
        emit estimatedSizeChanged();
    }
}

void RipJob::setSelectedForRip(bool sel) {
    if (m_selectedForRip != sel) {
        m_selectedForRip = sel;
        emit selectedForRipChanged();
    }
}

void RipJob::setExportedToTs(bool exp) {
    if (m_exportedToTs != exp) {
        m_exportedToTs = exp;
        emit exportedToTsChanged();
    }
}

void RipJob::setExportPath(const QString &path) {
    if (m_exportPath != path) {
        m_exportPath = path;
        emit exportPathChanged();
    }
}

void RipJob::addStream(MediaStreamData *stream) {
    if (stream && !m_streams.contains(stream)) {
        m_streams.append(stream);
        emit streamsChanged();
    }
}

void RipJob::clearStreams() {
    if (!m_streams.isEmpty()) {
        qDeleteAll(m_streams);
        m_streams.clear();
        emit streamsChanged();
    }
}