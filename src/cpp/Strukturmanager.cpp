#include "Strukturmanager.h"
#include "MediaJobManager.h"
#include "MediaEpisodes.h"
#include <QDebug>
#include <algorithm>

Strukturmanager::Strukturmanager(TreeManager *treeMgr, EpisodeTreeManager *episodeMgr, QObject *parent)
    : QObject(parent), m_treeManager(treeMgr), m_episodeTreeManager(episodeMgr)
{
}

bool Strukturmanager::singleSelectionMode() const {
    return m_singleSelectionMode;
}

void Strukturmanager::setSingleSelectionMode(bool singleMode) {
    if (m_singleSelectionMode != singleMode) {
        m_singleSelectionMode = singleMode;
        emit singleSelectionModeChanged();
        qDebug() << "[Strukturmanager] Single-Selection-Modus geändert auf:" << m_singleSelectionMode;
    }
}

void Strukturmanager::resetAllSelections() {
    qDebug() << "[Strukturmanager] Setze alle Selektionen zurück.";
    m_isSyncing = true;

    for (auto it = m_pgcChapterCheckStates.begin(); it != m_pgcChapterCheckStates.end(); ++it) {
        std::fill(it.value().begin(), it.value().end(), false);
    }

    m_isSyncing = false;
}

void Strukturmanager::enforceSingleSelection(int activeTitleIndex, int activePgcIndex) {
    if (!m_singleSelectionMode || m_isSyncing) return;

    m_isSyncing = true;
    qDebug() << "[Strukturmanager] Erzwungene Einzelselektion für Title:" << activeTitleIndex << "PGC:" << activePgcIndex;
    m_isSyncing = false;
}

void Strukturmanager::handlePgcSelectionChanged(int titleIndex, int pgcIndex, bool selected) {
    if (m_isSyncing) return;

    qDebug() << "[Strukturmanager] PGC Selektion geändert -> Title:" << titleIndex << "PGC:" << pgcIndex << "Selected:" << selected;

    if (selected && m_episodeTreeManager) {
        m_isSyncing = true;

        // Synchronisation von Links nach Rechts:
        // Ermittle über den MediaJobManager die zugehörige Episode und markiere sie im rechten Baum.
        auto &jobMgr = MediaJobManager::instance();
        QVariantMap epInfo = jobMgr.findEpisodeForNode(titleIndex, pgcIndex, 1);

        if (!epInfo.isEmpty()) {
            int targetEpNum = epInfo.value("episodeNumber", 1).toInt();
            int targetDisc = epInfo.value("discNumber", 1).toInt();
            qDebug() << "[Strukturmanager] Korrespondierende Episode gefunden -> Disc:" << targetDisc << "Episode:" << targetEpNum;
        }

        m_isSyncing = false;
    }

    syncPgcToChildren(titleIndex, pgcIndex, selected);
}

void Strukturmanager::handleEpisodeSelectionChanged(int episodeIndex, bool selected) {
    if (m_isSyncing) return;
    qDebug() << "[Strukturmanager] Episoden-Selektion geändert -> Episode-Index:" << episodeIndex << "Selected:" << selected;

    if (selected && m_treeManager && m_episodeTreeManager) {
        m_isSyncing = true;

        // Synchronisation von Rechts nach Links:
        // Ermittle über den MediaJobManager den korrespondierenden Node (Title/Chain) zur Episode
        // und selektiere diesen im linken Baum (TreeManager).

        m_isSyncing = false;
    }
}

void Strukturmanager::handleChapterSelectionChanged(int titleIndex, int pgcIndex, int chapterIndex, bool selected) {
    if (m_isSyncing) return;
    qDebug() << "[Strukturmanager] Kapitel-Selektion geändert -> Title:" << titleIndex << "PGC:" << pgcIndex << "Chapter:" << chapterIndex << "Selected:" << selected;

    QString key = QString("%1_%2").arg(titleIndex).arg(pgcIndex);
    if (m_pgcChapterCheckStates.contains(key) && chapterIndex >= 0 && chapterIndex < m_pgcChapterCheckStates[key].size()) {
        m_pgcChapterCheckStates[key][chapterIndex] = selected;
    }

    syncChildrenToPgc(titleIndex, pgcIndex);
}

void Strukturmanager::syncPgcToChildren(int titleIndex, int pgcIndex, bool selected) {
    m_isSyncing = true;

    QString key = QString("%1_%2").arg(titleIndex).arg(pgcIndex);
    if (m_pgcChapterCheckStates.contains(key)) {
        std::fill(m_pgcChapterCheckStates[key].begin(), m_pgcChapterCheckStates[key].end(), selected);
    }

    m_isSyncing = false;
}

void Strukturmanager::syncChildrenToPgc(int titleIndex, int pgcIndex) {
    if (!m_treeManager) return;

    m_isSyncing = true;

    bool hasActiveChapters = false;
    QString key = QString("%1_%2").arg(titleIndex).arg(pgcIndex);
    if (m_pgcChapterCheckStates.contains(key)) {
        for (bool checked : m_pgcChapterCheckStates[key]) {
            if (checked) {
                hasActiveChapters = true;
                break;
            }
        }
    }

    qDebug() << "[Strukturmanager] Sync Kinder -> PGC [" << titleIndex << "," << pgcIndex << "] Status aktiv:" << hasActiveChapters;

    m_isSyncing = false;
}

void Strukturmanager::addChapterToPgc(int titleIndex, int pgcIndex, ChapterItem *item) {
    QString key = QString("%1_%2").arg(titleIndex).arg(pgcIndex);
    m_pgcChapters[key].append(item);
    m_pgcChapterCheckStates[key].append(false);
}

QVariantList Strukturmanager::getChaptersForPgc(int titleIndex, int pgcIndex) const {
    QVariantList list;
    QString key = QString("%1_%2").arg(titleIndex).arg(pgcIndex);
    if (m_pgcChapters.contains(key)) {
        for (ChapterItem *item : m_pgcChapters[key]) {
            QVariantMap map;
            map["index"] = item->index();
            map["startTime"] = item->startTime();
            map["startFrame"] = item->startFrame();
            map["name"] = item->name();
            list.append(map);
        }
    }
    return list;
}