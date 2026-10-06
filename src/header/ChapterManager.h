#pragma once

#include <QAbstractListModel>
#include <QList>
#include "ChapterItem.h"

class ChapterManager : public QAbstractListModel {
    Q_OBJECT

public:
    enum ChapterRoles {
        IndexRole = Qt::UserRole + 1,
        StartTimeRole,
        StartFrameRole,
        NameRole,
        ChapterObjectRole
    };

    explicit ChapterManager(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // QML Invokables
    Q_INVOKABLE void loadChaptersForJob(int titleIndex, int angleIndex = 1);
    Q_INVOKABLE void setChapterName(int index, const QString &newName);
    Q_INVOKABLE void fetchChapterNamesFromInet(); // Platzhalter für Online-Abfrage (z.B. TheMovieDB / TVDB)

private:
    QList<ChapterItem*> m_chapters;
};