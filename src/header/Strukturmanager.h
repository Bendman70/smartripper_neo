#pragma once

#include <QObject>
#include <QVector>
#include <QMap>
#include <QVariantList>
#include "TreeManager.h"
#include "EpisodeTreeManager.h"
#include "ChapterItem.h"

class Strukturmanager : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool singleSelectionMode READ singleSelectionMode WRITE setSingleSelectionMode NOTIFY singleSelectionModeChanged)
    Q_PROPERTY(TreeManager* treeManager READ treeManager CONSTANT)
    Q_PROPERTY(EpisodeTreeManager* episodeTreeManager READ episodeTreeManager CONSTANT)

public:
    explicit Strukturmanager(TreeManager *treeMgr, EpisodeTreeManager *episodeMgr, QObject *parent = nullptr);
    ~Strukturmanager() override = default;

    bool singleSelectionMode() const;
    void setSingleSelectionMode(bool singleMode);

    TreeManager* treeManager() const { return m_treeManager; }
    EpisodeTreeManager* episodeTreeManager() const { return m_episodeTreeManager; }

    // Steuerung und Event-Handling für QML / C++
    Q_INVOKABLE void handlePgcSelectionChanged(int titleIndex, int pgcIndex, bool selected);
    Q_INVOKABLE void handleEpisodeSelectionChanged(int episodeIndex, bool selected);
    Q_INVOKABLE void handleChapterSelectionChanged(int titleIndex, int pgcIndex, int chapterIndex, bool selected);

    // Initialisierung & Status-Resets nach Rip / Import
    Q_INVOKABLE void resetAllSelections();
    Q_INVOKABLE void enforceSingleSelection(int activeTitleIndex, int activePgcIndex);

    // Kapitel-Verwaltung direkt im Strukturmanager
    void addChapterToPgc(int titleIndex, int pgcIndex, ChapterItem *item);
    Q_INVOKABLE QVariantList getChaptersForPgc(int titleIndex, int pgcIndex) const;

signals:
    void singleSelectionModeChanged();

private:
    void syncPgcToChildren(int titleIndex, int pgcIndex, bool selected);
    void syncChildrenToPgc(int titleIndex, int pgcIndex);

    TreeManager *m_treeManager = nullptr;
    EpisodeTreeManager *m_episodeTreeManager = nullptr;

    // Interne Speicherung der Kapitel und deren Check-States pro PGC
    QMap<QString, QVector<ChapterItem*>> m_pgcChapters;
    QMap<QString, QVector<bool>> m_pgcChapterCheckStates;

    bool m_singleSelectionMode = true;
    bool m_isSyncing = false;
};