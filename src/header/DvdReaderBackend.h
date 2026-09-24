#pragma once

#include <QObject>
#include <QString>
#include <QAbstractListModel>
#include <QVector>
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>

#include "TitleTreeModel.h"
#include "ChapterModel.h"
#include "CombinedStreamModel.h"
#include "StreamFilterManager.h"

// --- Hilfs-Structs für die IFO-Stream-Rohdaten ---
struct AudioStreamInfo {
    int streamId = 0;
    int audioFormat = 0;
    int channels = 0;
    int sampleRate = 0;
    char languageCode[2] = {0, 0};
};

struct SubtitleStreamInfo {
    int streamId = 0;
    char languageCode[2] = {0, 0};
};

struct AngleItem {
    int angleNumber;
    QString duration;
    QVector<ChapterItem> chapters;

    // --- Echte Streams pro Angle ---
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

class DvdReaderBackend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString dvdTitle READ getDvdTitle NOTIFY dvdTitleChanged)
    Q_PROPERTY(QAbstractListModel* titleModel READ titleModel CONSTANT)
    Q_PROPERTY(ChapterModel* chapterModel READ chapterModel CONSTANT)
    Q_PROPERTY(CombinedStreamModel* combinedStreamModel READ combinedStreamModel CONSTANT)
    Q_PROPERTY(StreamFilterManager* filterManager READ filterManager CONSTANT)

public:
    enum OperationMode {
        ModeMovie = 0,
        ModeSeries = 1,
        ModeBackup = 2
    };
    Q_ENUM(OperationMode);

    explicit DvdReaderBackend(QObject *parent = nullptr);

    QString getDvdTitle() const;

    QAbstractListModel* titleModel() const;
    ChapterModel* chapterModel() const;
    StreamFilterManager* filterManager() const { return m_filterManager; }
    CombinedStreamModel* combinedStreamModel() const { return m_streamModel; }

    Q_INVOKABLE void selectStreamForFilters(int index);
    Q_INVOKABLE void prepareFilterOptionsForActiveStream();
    Q_INVOKABLE void addFilterToActiveStream(const QString &filterId);
    Q_INVOKABLE void removeSelectedFilter(int filterIndex);
    Q_INVOKABLE bool openAndParseDvd(const QString &strDevicePath);
    Q_INVOKABLE QString getSystemMountPoint();
    Q_INVOKABLE void parseDvdMetadata(const QString &mountPath);
    Q_INVOKABLE void loadDvdData();
    Q_INVOKABLE void selectTitleOrAngle(int titleIndex, int pgcIndex, int angleIndex);
    Q_INVOKABLE void setOperationMode(int mode);

signals:
    void dvdTitleChanged();
    void appendToConsole(const QString &message);
    void operationModeChanged(int mode);
    void requestTreeSelection(int titleIndex, int pgcIndex, int angleIndex);
    void combinedStreamModelChanged();

private:
    int m_operationMode = ModeMovie;
    QString strDvdTitle;
    QVector<CombinedStreamItem> m_combinedStreams;
    QVector<TitleItem> m_dvdTitles;

    TitleTreeModel *m_titleModel;
    ChapterModel *m_chapterModel;
    CombinedStreamModel *m_streamModel;
    StreamFilterManager *m_filterManager = new StreamFilterManager(this);

    void updateTreeModelNodes();
    void loadStreamsForAngle(const AngleItem &angleItem);
    QString convertDvdTimeToQString(const dvd_time_t &dvdTime) const;
    QString decodeAudioType(int format, int channels) const;
    QString buildCompleteFilterGraph();
};