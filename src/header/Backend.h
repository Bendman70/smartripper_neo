#pragma once

#include <QObject>
#include <QAbstractListModel>
#include <QVector>

#include "system/SystemIntegration.h"
#include "TreeManager.h"
#include "ChapterManager.h"
#include "StreamManager.h"
#include "FilterManager.h"
#include "CodecManager.h"
#include "MediaJobManager.h"
#include "DvdReader.h"
#include "DvdAnalyzer.h"
#include "DriveManager.h"
#include "RipManager.h"
#include "metadata/MetadataAggregator.h"

class Backend : public QObject {
    Q_OBJECT

    Q_PROPERTY(TreeManager* treeManager READ treeManager CONSTANT)
    Q_PROPERTY(ChapterManager* chapterManager READ chapterManager CONSTANT)
    Q_PROPERTY(StreamManager* streamManager READ streamManager CONSTANT)
    Q_PROPERTY(FilterManager* filterManager READ filterManager CONSTANT)
    Q_PROPERTY(CodecManager* codecManager CONSTANT)
    Q_PROPERTY(MediaJobManager* mediaJobManager READ mediaJobManager CONSTANT)
    Q_PROPERTY(DvdReader* dvdReader READ dvdReader CONSTANT)
    Q_PROPERTY(DriveManager* driveManager READ driveManager CONSTANT)
    Q_PROPERTY(RipManager* ripManager READ ripManager CONSTANT)

    Q_PROPERTY(int operationMode READ operationMode WRITE setOperationMode NOTIFY operationModeChanged)
    Q_PROPERTY(bool isOnline READ isOnline NOTIFY onlineChanged)
    Q_PROPERTY(QString dvdTitle READ dvdTitle NOTIFY dvdTitleChanged)
    Q_PROPERTY(QString dvdPath READ dvdPath NOTIFY dvdPathChanged)

public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend();

    DvdReader* dvdReader() const {
        return &DvdReader::instance();
    }

    TreeManager* treeManager() const;
    ChapterManager* chapterManager() const;
    StreamManager* streamManager() const;
    FilterManager* filterManager() const;
    CodecManager* codecManager() const;
    MediaJobManager* mediaJobManager() const;
    DriveManager* driveManager() const;
    RipManager* ripManager() const;

    int operationMode() const;
    void setOperationMode(int mode);
    QString dvdTitle() const { return m_dvdTitle; }
    QString dvdPath() const { return m_dvdPath; }
    void prepareCodecOptionsForActiveStream(const QString &streamType);

    // --- Multi-Disk & Projekt-Steuerung für das Frontend ---
    Q_INVOKABLE void addDisc(const QString &sourcePath, const QString &customTitle = QString());
    Q_INVOKABLE void clearProject(bool deleteFiles);

    // Hilfsfunktionen & Aktionen
    Q_INVOKABLE QString getSystemMountPoint();
    Q_INVOKABLE void reloadDvd();

    Q_INVOKABLE void confirmModeChange(bool accepted);
    Q_INVOKABLE void handleDiskChangeConfirmed();

    bool isOnline() const;

signals:
    void appendToConsole(const QString &message);
    void operationModeChanged();
    void showAppDialog(const QString &title, const QString &message, int warningLevel, bool showCancel);
    void onlineChanged();
    void dvdTitleChanged();
    void dvdPathChanged();
    void suggestTitle(const QString &title);

private slots:
    void handleDvdParsed(const QString &title, const QVector<TitleItem> &titles);

private:
    bool validateDiscIndexVsTitle(int discIndex, const QString &title);

    TreeManager *m_treeManager = nullptr;
    ChapterManager *m_chapterManager = nullptr;
    StreamManager *m_streamManager = nullptr;
    FilterManager *m_filterManager = nullptr;
    CodecManager *m_codecManager = nullptr;
    MetadataAggregator *m_metadataAggregator = nullptr;
    DriveManager *m_driveManager = nullptr;
    RipManager *m_ripManager = nullptr;
    QScopedPointer<SystemIntegration> m_systemIntegration;

    int m_discIndex = 0;
    int m_operationMode = 0;
    int m_pendingDetectedMode = 0;
    MediaMetadata m_latestAggregatedMetadata;
    QString m_dvdTitle;
    QString m_dvdPath;
    QVector<TitleItem> m_parsedTitles;
};