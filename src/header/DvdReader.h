#pragma once

#include <QObject>
#include <QString>
#include <QVector>
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>

#include "ChapterItem.h"

// --- Rohdaten-Structs für die IFO-Struktur ---
struct AudioStreamInfo {
    int streamId = 0;
    int audioFormat = 0;
    int channels = 0;
    int sampleRate = 0;
    char languageCode[2] = {0, 0};
    QString language = "und"; // Aufbereiteter ISO-Sprachcode (z.B. "de", "en")
};

struct SubtitleStreamInfo {
    int streamId = 0;
    char languageCode[2] = {0, 0};
    QString language = "und"; // Aufbereiteter ISO-Sprachcode für Untertitel
};

struct CellSectorRange {
    quint32 firstSector;
    quint32 lastSector;
};

struct AngleItem {
    int angleNumber;
    QString duration;
    QVector<CellSectorRange> cellSectors; // Sektor-Grenzen für exaktes Auslesen
    QVector<ChapterItem*> chapters;
    QVector<AudioStreamInfo> audioStreams;
    QVector<SubtitleStreamInfo> subtitleStreams;
};

struct ProgramChainItem {
    int pgcNumber;
    QVector<AngleItem> angles;
};

struct TitleItem {
    int titleNumber;
    QString sizeInfo;
    QVector<ProgramChainItem> pgcs;
};

class DvdReader : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString dvdTitle READ getDvdTitle NOTIFY dvdTitleChanged)

public:
    explicit DvdReader(QObject *parent = nullptr);
    ~DvdReader() override;
    static DvdReader& instance();

    QVector<TitleItem> getParsedTitles() const { return m_parsedTitles; }
    QString getDvdTitle() const { return m_dvdTitle; }
    QString getDvdPath() const { return m_dvdPath; }

    Q_INVOKABLE bool openAndParseDvd(const QString &strDevicePath);
    Q_INVOKABLE QString getSystemMountPoint();

signals:
    void dvdTitleChanged();
    void dvdParsed(const QString &title, const QVector<TitleItem> &titles);
    void appendToConsole(const QString &message);

private:
    QString m_dvdTitle;
    QString m_dvdPath;
    QVector<TitleItem> m_parsedTitles;

    QString resolveDvdPath(const QString &inputPath) const;
    QString convertDvdTimeToQString(const dvd_time_t &dvdTime) const;
    QString convertLanguageCode(const char langCode[2]) const; // Zentrale Hilfsfunktion für Sprachcodes
};