#pragma once

#include <QObject>
#include <QAbstractItemModel>
#include <QVector>
#include <QUrl>

#include "DvdReader.h"
#include "TreeManager.h"
#include "StreamManager.h"
#include "FilterManager.h"
#include "CodecManager.h"
#include "MediaJobManager.h"
#include "WorkspaceManager.h"
#include "DerWaechterImWasser.h"
#include "EpisodeTreeManager.h"
#include "AppMessageBoxHandler.h"
#include "DriveManager.h"
#include "Strukturmanager.h"
#include "MetadataManager.h"
#include "../cpp/system/SystemIntegration.h"

class Backend : public QObject {
    Q_OBJECT

    Q_PROPERTY(Strukturmanager* strukturmanager READ strukturmanager CONSTANT)
    Q_PROPERTY(MetadataManager* metadataManager READ metadataManager CONSTANT)

    Q_PROPERTY(StreamManager* streamManager READ streamManager CONSTANT)
    Q_PROPERTY(FilterManager* filterManager READ filterManager CONSTANT)
    Q_PROPERTY(CodecManager* codecManager CONSTANT)
    Q_PROPERTY(MediaJobManager* mediaJobManager READ mediaJobManager CONSTANT)
    Q_PROPERTY(WorkspaceManager* workspaceManager READ workspaceManager CONSTANT)
    Q_PROPERTY(DerWaechterImWasser* derWaechterImWasser READ derWaechterImWasser CONSTANT)
    Q_PROPERTY(QAbstractItemModel* streamModel READ streamModel CONSTANT)

    Q_PROPERTY(int operationMode READ operationMode WRITE setOperationMode NOTIFY operationModeChanged)
    Q_PROPERTY(bool isOnline READ isOnline NOTIFY onlineChanged)
    Q_PROPERTY(QVector<DriveManager*> drives READ drives NOTIFY drivesChanged)
    Q_PROPERTY(EpisodeTreeManager* episodeTreeManager READ episodeTreeManager CONSTANT)

public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend() override;

    Strukturmanager* strukturmanager() const { return m_strukturmanager; }
    MetadataManager* metadataManager() const { return m_metadataManager; }

    TreeManager* treeManager() const { return m_treeManager; }
    StreamManager* streamManager() const { return m_streamManager; }
    FilterManager* filterManager() const { return m_filterManager; }
    CodecManager* codecManager() const { return m_codecManager; }
    MediaJobManager* mediaJobManager() const;
    WorkspaceManager* workspaceManager() const { return m_workspaceManager; }
    DerWaechterImWasser* derWaechterImWasser() const { return m_waechter; }
    EpisodeTreeManager* episodeTreeManager() const { return m_episodeTreeManager; }
    QAbstractItemModel* streamModel() const;

    int operationMode() const;
    void setOperationMode(int mode);

    QVector<DriveManager*> drives() const;
    bool isOnline() const;

    Q_INVOKABLE void addToProject(const QString &sourcePath = QString(), const QString &customTitle = QString());
    Q_INVOKABLE void addCurrentSelectionToProject(const QString &customTitle = QString());
    Q_INVOKABLE void clearProject(bool deleteFiles);
    Q_INVOKABLE void handleDiskChangeConfirmed();
    Q_INVOKABLE void createNewProject();

    Q_INVOKABLE void handleDialogResponse(bool accepted);
    Q_INVOKABLE void saveSessionToFile(const QString &fileUrl);
    Q_INVOKABLE void loadSessionFromFile(const QUrl &fileUrl);

    Q_INVOKABLE bool hasRecoverySession() const;
    Q_INVOKABLE void loadRecoverySession();
    Q_INVOKABLE void checkAndPromptRecovery();
    Q_INVOKABLE void discardRecoverySession();

    // Streams & Filter UI-Delegationen
    Q_INVOKABLE void selectStreamForFilters(int index);
    Q_INVOKABLE void prepareFilterOptionsForActiveStream();
    Q_INVOKABLE void removeSelectedFilter();
    Q_INVOKABLE void selectStreamForCodec(int index);
    Q_INVOKABLE void prepareCodecOptionsForActiveStream();

signals:
    void appendToConsole(const QString &message);
    void operationModeChanged();
    void showAppDialog(const QString &title, const QString &message, int warningLevel, bool showCancel);
    void onlineChanged();
    void drivesChanged();
    void suggestTitle(const QString &title);
    void requestTreeSelection(int titleIndex, int pgcIndex, int angleIndex);

private slots:
    void handleDvdParsed(const QString &title, const QVector<TitleItem> &titles);
    void autoSaveSession();

private:
    bool validateDiscIndexVsTitle(int discIndex, const QString &title);

    TreeManager *m_treeManager = nullptr;
    StreamManager *m_streamManager = nullptr;
    FilterManager *m_filterManager = nullptr;
    CodecManager *m_codecManager = nullptr;
    WorkspaceManager *m_workspaceManager = nullptr;
    DerWaechterImWasser *m_waechter = nullptr;
    EpisodeTreeManager *m_episodeTreeManager = nullptr;

    Strukturmanager *m_strukturmanager = nullptr;
    MetadataManager *m_metadataManager = nullptr;

    QScopedPointer<SystemIntegration> m_systemIntegration;
    AppMessageBoxHandler *m_messageBoxHandler = nullptr;

    int m_discIndex = 0;
    int m_operationMode = 0;
    QUrl m_pendingFileUrl;
};