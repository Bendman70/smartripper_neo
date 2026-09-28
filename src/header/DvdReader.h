#ifndef DVDREADER_H
#define DVDREADER_H

#include <QString>
#include <QVector>
#include "ChapterModel.h"

// Offizieller libdvdread-Header für DVD-Strukturen (definiert u.a. dvd_time_t)
#include <dvdread/ifo_types.h>

// ==========================================
// DVD Datenstrukturen
// ==========================================
struct AudioStreamInfo {
    int streamId;
    int audioFormat;
    int channels;
    int sampleRate;
    char languageCode[2];
};

struct SubtitleStreamInfo {
    int streamId;
    char languageCode[2];
};

struct AngleItem {
    int angleNumber;
    QString duration;
    QVector<ChapterItem> chapters;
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

// ==========================================
// DvdReader Klasse
// ==========================================
class DvdReader {
public:
    DvdReader();
    ~DvdReader();

    QString getSystemMountPoint();
    QString resolveDvdPath(const QString &inputPath);
    bool openAndParseDvd(const QString &strDevicePath, QVector<TitleItem> &outTitles, QString &outDvdTitle);

private:
    QString convertDvdTimeToQString(const dvd_time_t &dvdTime) const;
    QString decodeAudioType(int format, int channels) const;
};

#endif // DVDREADER_H