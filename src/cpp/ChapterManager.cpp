#include "ChapterManager.h"
#include "MediaJobManager.h"

ChapterManager::ChapterManager(QObject *parent) : QAbstractListModel(parent) {
    // Optional: Automatisch lauschen, wenn sich der aktive Job ändert,
    // um die Kapitel direkt neu zu laden.
    connect(&MediaJobManager::instance(), &MediaJobManager::activeJobChanged, this, [this]() {
        auto *activeJob = MediaJobManager::instance().activeJob();
        if (activeJob) {
            loadChaptersForJob(activeJob->property("titleIndex").toInt(),
                               activeJob->property("angleIndex").toInt());
        } else {
            beginResetModel();
            qDeleteAll(m_chapters);
            m_chapters.clear();
            endResetModel();
        }
    });
}

int ChapterManager::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) return 0;
    return m_chapters.size();
}

QVariant ChapterManager::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_chapters.size()) return QVariant();

    auto chapter = m_chapters.at(index.row());
    switch (role) {
    case IndexRole:         return chapter->index();
    case StartTimeRole:     return chapter->startTime();
    case StartFrameRole:    return chapter->startFrame();
    case NameRole:          return chapter->name();
    case ChapterObjectRole: return QVariant::fromValue(chapter);
    default: return QVariant();
    }
}

QHash<int, QByteArray> ChapterManager::roleNames() const {
    return {
        {IndexRole, "chapterIndex"},
        {StartTimeRole, "startTime"},
        {StartFrameRole, "startFrame"},
        {NameRole, "chapterName"},
        {ChapterObjectRole, "chapterObject"}
    };
}

void ChapterManager::loadChaptersForJob(int titleIndex, int angleIndex /* oder direkt über den Job */) {
    beginResetModel();
    qDeleteAll(m_chapters);
    m_chapters.clear();

    auto *activeJob = MediaJobManager::instance().activeJob();
    if (activeJob) {
        // Angenommen, MediaJob stellt eine Methode bereit, um seine Kapitel zu holen:
        // const auto &jobChapters = activeJob->chapters();
        // Für den Übergang kannst du die Kapitel auch direkt aus dem Job-Objekt auslesen:

        // Beispiel, wenn MediaJob die ChapterItem-Zeiger hält:
        for (ChapterItem *chap : activeJob->chapters()) {
            if (chap) {
                // Wir spiegeln/übernehmen sie für die Anzeige im Model
                m_chapters.append(new ChapterItem(
                    chap->index(),
                    chap->startTime(),
                    chap->startFrame(),
                    chap->name(),
                    this
                    ));
            }
        }
    }

    endResetModel();
}

void ChapterManager::setChapterName(int index, const QString &newName) {
    if (index >= 0 && index < m_chapters.size()) {
        m_chapters[index]->setName(newName);

        // Benachrichtige das UI, dass sich die Daten in dieser Zeile (für die Rolle "chapterName") geändert haben:
        QModelIndex idx = createIndex(index, 0);
        emit dataChanged(idx, idx, {NameRole});
    }
}

void ChapterManager::fetchChapterNamesFromInet() {
    // Hier greifst du später z.B. auf eine Web-API zu und benennst die Kapitel um
}