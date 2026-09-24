#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>

struct ChapterItem {
    int chapterNumber = 0;
    bool isChecked = true;
    QString duration = "00:00:00";
    QString titleText;      // Platz für z.B. aus dem Internet geladene Kapitelnamen (z.B. "Theatrical Trailer" oder "Chapter 1")
    bool isOnlineData = false; // Flag, ob die Daten vom INet verfeinert wurden
};

class ChapterModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        ChapterNumberRole = Qt::UserRole + 1,
        IsCheckedRole,
        DurationRole,
        TitleTextRole,
        IsOnlineDataRole
    };

    explicit ChapterModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    QHash<int, QByteArray> roleNames() const override;

    // Methoden zum Befüllen und Aktualisieren
    void setChapters(const QVector<ChapterItem> &chapters);
    void updateChapterMetadata(int chapterNumber, const QString &newTitle);

    QVector<ChapterItem> getChapters() const { return m_chapters; }

private:
    QVector<ChapterItem> m_chapters;
};