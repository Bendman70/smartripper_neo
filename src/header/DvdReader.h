#pragma once

#include <QObject>
#include <QRecursiveMutex>
#include <QString>
#include <QVector>
#include <dvdread/dvd_reader.h>
#include <dvdread/ifo_types.h>

#include "ChapterItem.h"
#include "DvdNativeValidation.h"

// ============================================================================
// STREAM-ATTRIBUTE (Hängen direkt an der Chain / PGC)
// ============================================================================

struct VideoStreamInfo {
    int streamId = 0xE0;         // Standard MPEG-2 Video Stream-ID in VOBs
    QString codec = "MPEG-2";
    int width = 720;
    int height = 576;
    QString aspectRatio = "16:9";
    double fps = 25.0;
    int delayMs = 0;
};

struct AudioStreamInfo {
    int logicalId = 0;           // Laufende Spur-Nummer (0..7)
    int streamId = 0;            // Echte VOB-Stream-ID (z.B. 0x80 für AC3)
    int audioFormat = 0;         // 0=AC3, 2=MPEG1, 3=MPEG2ext, 4=LPCM, 6=DTS
    QString codecName = "AC3";
    int channels = 2;
    int sampleRate = 48000;
    char languageCode[2] = {0, 0};
    QString language = "und";    // ISO-Sprachcode (z.B. "de", "en")
    int delayMs = 0;             // Audio-Delay in ms relativ zum Video-PTS
};

struct SubtitleStreamInfo {
    int logicalId = 0;           // Laufende Spur-Nummer (0..31)
    int streamId = 0;            // Echte VOB-Stream-ID (z.B. 0x20 .. 0x3F)
    char languageCode[2] = {0, 0};
    QString language = "und";    // ISO-Sprachcode (z.B. "de", "en")
    int delayMs = 0;             // Subtitle-Delay in ms
};

// ============================================================================
// BAUMSTRUKTUR: Root (DVD) -> Title -> Chain (PGC) -> Streams, Chapters, Angles
// ============================================================================

struct DvdChapterNode {
    int number = 0;              // Kapitelnummer (1-basiert)
    QString startTime = "00:00:00";
    QString duration = "00:00:00";  // Direkte Laufzeit des Kapitels
    int startFrame = 0;
    quint32 startSector = 0;
    quint32 lastSector = 0;

    // --- Menü-Informationen (90%-Lösung) ---
    bool isMenuTarget = false;
    int menuOrderIndex = -1;

    QVector<DvdChapterNode> subChapters; // Hierarchie für feinere Unterkapitel
};

struct DvdAngleNode {
    int number = 0;              // Reine Angle-Nummer (1-basiert)
    QString duration = "00:00:00";
    QVector<CellSectorRange> cellSectors;
};

struct DvdChainNode {
    int number = 0;              // Reine Chain/PGC-Nummer (1-basiert)
    QString duration = "00:00:00";
    bool exportedToTs = false;
    QString exportPath;          // Absoluter Dateipfad zum gerippten .ts-File

    // --- Menü-Informationen (90%-Lösung) ---
    bool isMenuTarget = false;
    int menuOrderIndex = -1;

    // Streams hängen direkt an der Chain
    VideoStreamInfo videoStream;
    QVector<AudioStreamInfo> audioStreams;
    QVector<SubtitleStreamInfo> subtitleStreams;

    // Kapitel und Angles dieser Chain
    QVector<DvdChapterNode> chapters;
    QVector<DvdAngleNode> angles;
    bool hasInvalidSectorRanges = false;
};

struct DvdTitleNode {
    int number = 0;              // Reine Titelnummer (1-basiert)
    int vtsNumber = 0;           // Zugehöriges Video Title Set auf der DVD
    QVector<DvdChainNode> chains;
};

struct DvdDiscNode {
    QString discName;            // Root trägt den DVD-Namen
    QString devicePath;
    bool isHardcore = false;
    QVector<DvdTitleNode> titles;

    void clear() {
        discName.clear();
        devicePath.clear();
        isHardcore = false;
        titles.clear();
    }
};

// --- Legacy-Structs für Abwärtskompatibilität ---
struct AngleItem {
    int angleNumber;
    QString duration;
    QVector<CellSectorRange> cellSectors;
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

    // --- Einmalige Befüllung nach dem Einlegen der Disc ---
    Q_INVOKABLE bool openAndParseDvd(const QString &strDevicePath);
    Q_INVOKABLE QString getSystemMountPoint();

    // --- Baum-Getter (1-basierte Nummerierung) ---
    const DvdDiscNode& getDiscTree() const { return m_discTree; }
    DvdDiscNode snapshotDiscTree() const;
    QString getDiscName() const { return m_discTree.discName; }

    QVector<int> getTitleNumbers() const;
    const DvdTitleNode* getTitle(int titleNumber) const;

    QVector<int> getChainNumbers(int titleNumber) const;
    const DvdChainNode* getChain(int titleNumber, int chainNumber) const;

    // Stream-Getter auf Chain-Ebene
    VideoStreamInfo getVideoStream(int titleNumber, int chainNumber) const;
    QVector<AudioStreamInfo> getAudioStreams(int titleNumber, int chainNumber) const;
    QVector<SubtitleStreamInfo> getSubtitleStreams(int titleNumber, int chainNumber) const;

    void setAudioDelay(int titleNumber, int chainNumber, int streamId, int delayMs);
    void setSubtitleDelay(int titleNumber, int chainNumber, int streamId, int delayMs);

    // Kapitel- & Angle-Getter auf Chain-Ebene
    QVector<DvdChapterNode> getChapters(int titleNumber, int chainNumber) const;
    QVector<int> getChapterNumbers(int titleNumber, int chainNumber) const;

    QVector<int> getAngleNumbers(int titleNumber, int chainNumber) const;
    const DvdAngleNode* getAngle(int titleNumber, int chainNumber, int angleNumber = 1) const;

    // --- Debugging ---
    Q_INVOKABLE void dumpTreeToDebug() const;

    // --- Legacy-Getter ---
    QVector<TitleItem> getParsedTitles() const { return m_parsedTitles; }
    QString getDvdTitle() const { return m_dvdTitle; }
    QString getDvdPath() const { return m_dvdPath; }

signals:
    void dvdTitleChanged();
    void dvdParsed(const QString &title, const QVector<TitleItem> &titles);
    void discTreeReady(const QString &discName);
    void appendToConsole(const QString &message);

private:
    mutable QRecursiveMutex m_treeMutex;
    DvdDiscNode m_discTree;

    QString m_dvdTitle;
    QString m_dvdPath;
    QVector<TitleItem> m_parsedTitles;

    QString resolveDvdPath(const QString &inputPath) const;
    QString convertDvdTimeToQString(const dvd_time_t &dvdTime) const;
    QString convertLanguageCode(const char langCode[2]) const;
    bool checkHardcoreForVts(ifo_handle_t *vts_ifo) const;
};

Q_DECLARE_METATYPE(DvdDiscNode)