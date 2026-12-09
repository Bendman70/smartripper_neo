#pragma once

#include "DvdReader.h"
#include "DvdAnalyzer.h"
#include <QObject>
#include <QString>
#include <QElapsedTimer>
#include <QFuture>
#include <QVariantList>
#include <QVariantMap>
#include <atomic>

class DriveManager;

struct RipStartSnapshot {
    QString sourcePath;
    QString targetPath;
    QString dvdName;
    DvdDiscNode discTree;
    int discIndex = 1;
    int seriesType = 0;
    QList<DvdAnalyzer::MainFeature> targetFeatures;
    QString devicePath;
    double storedDriveSpeed = 0.0;
};

class RipManager : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool isRipping READ isRipping NOTIFY isRippingChanged)
    Q_PROPERTY(double progressPercent READ progressPercent NOTIFY progressChanged)
    Q_PROPERTY(qint64 bytesRead READ bytesRead NOTIFY progressChanged)
    Q_PROPERTY(qint64 bytesTotal READ bytesTotal NOTIFY progressChanged)
    Q_PROPERTY(double bytesPerSecond READ bytesPerSecond NOTIFY progressChanged)
    Q_PROPERTY(QVariantList writtenFilesModel READ writtenFilesModel NOTIFY writtenFilesModelChanged)
    Q_PROPERTY(double inputKb READ inputKb NOTIFY statsChanged)
    Q_PROPERTY(double outputKb READ outputKb NOTIFY statsChanged)
    Q_PROPERTY(QString elapsedTimeStr READ elapsedTimeStr NOTIFY statsChanged)
    Q_PROPERTY(QString remainingTimeStr READ remainingTimeStr NOTIFY statsChanged)
    Q_PROPERTY(double speedKbS READ speedKbS NOTIFY statsChanged)
    Q_PROPERTY(double dvdSpeedMultiplier READ dvdSpeedMultiplier NOTIFY statsChanged)

public:
    enum class State {
        Idle,
        Running,
        Stopping
    };

    struct FileOutcome {
        bool opened = false;
        bool readSucceeded = false;
        bool writeSucceeded = false;
        bool closed = false;
        bool cancelled = false;
        quint64 expectedBytes = 0;
        quint64 writtenBytes = 0;
    };

    struct ProgressSnapshot {
        qint64 bytesRead = 0;
        qint64 bytesTotal = 0;
        double bytesPerSecond = 0.0;
        quint64 inputBytes = 0;
        quint64 outputBytes = 0;
        QString elapsedTimeStr;
        QString remainingTimeStr;
        double speedKbS = 0.0;
        double dvdSpeedMultiplier = 0.0;
        bool appendFile = false;
        bool updateFile = false;
        int fileIndex = -1;
        QVariantMap fileEntry;
    };

    explicit RipManager(DriveManager *driveManager, QObject *parent = nullptr);
    ~RipManager();

    RipManager& operator=(const RipManager&) = delete;

    static RipStartSnapshot buildSnapshot(const DvdDiscNode &discTree,
                                          int discIndex,
                                          int seriesType,
                                          const QList<DvdAnalyzer::MainFeature> &targetFeatures,
                                          const QString &devicePath = QString(),
                                          double storedDriveSpeed = 0.0);

    static bool isFileOutcomeSuccessful(const FileOutcome &outcome, QString *errorMessage = nullptr);

    bool isRipping() const;
    State state() const { return m_state; }
    qint64 bytesRead() const;
    qint64 bytesTotal() const;
    double bytesPerSecond() const;
    QVariantList writtenFilesModel() const { return m_writtenFiles; }
    double inputKb() const { return m_inputBytes / 1024.0; }
    double outputKb() const { return m_outputBytes / 1024.0; }
    QString elapsedTimeStr() const { return m_elapsedTimeStr; }
    QString remainingTimeStr() const { return m_remainingTimeStr; }
    double speedKbS() const { return m_speedKbS; }
    double dvdSpeedMultiplier() const { return m_dvdSpeedMultiplier; }
    double progressPercent() const { return m_bytesTotal > 0 ? (static_cast<double>(m_bytesRead) / m_bytesTotal) * 100.0 : 0.0; }

void applyProgressSnapshot(const ProgressSnapshot &snapshot);

public slots:
    void startRip(const QString &sourcePath, const QString &targetPath, const QString &dvdName);
    void startRipWithSnapshot(const RipStartSnapshot &snapshot);
    void cancelRip();
    void stopAndWait();

signals:
    void isRippingChanged();
    void progressChanged();
    void ripFinished(bool success, const QString &message);
    void writtenFilesModelChanged();
    void statsChanged();

    //Signal bei erfolgreichem Abschluss zur Übergabe des Baums ---
    void ripCompletedWithTree(bool success, const DvdDiscNode &discTree, int discIndex);

    void threadFatalErrorOccurred(const QString &errorMessage);
    void threadDiscErrorOccurred(const QString &errorMessage);

private:
    struct WorkItem {
        int titleIndex = -1;
        int chainIndex = -1;
        int vtsNumber = 0;
        int titleNumber = 0;
        int chainNumber = 0;
        int angleNumber = 1;
        QVector<CellSectorRange> ranges;
        quint64 totalBytes = 0;
    };

    struct CompletionResult {
        bool success = false;
        bool cancelled = false;
        QString message;
        DvdDiscNode discTree;
        int discIndex = 1;
        quint64 bytesRead = 0;
        QStringList discErrors;
        QStringList fatalErrors;
    };

    QList<WorkItem> buildWorkItems(const RipStartSnapshot &snapshot, QStringList *errors) const;

    DriveManager *m_driveManager = nullptr;

    State m_state = State::Idle;
    bool m_isRipping = false;
    bool m_destroying = false;
    quint64 m_generation = 0;
    std::atomic<bool> m_cancelRequested{false};
    qint64 m_bytesRead = 0;
    qint64 m_bytesTotal = 0;
    double m_bytesPerSecond = 0.0;
    quint64 m_inputBytes = 0;
    quint64 m_outputBytes = 0;
    QString m_elapsedTimeStr = "00:00";
    QString m_remainingTimeStr = "--:--";
    double m_speedKbS = 0.0;
    double m_dvdSpeedMultiplier = 0.0;

    QElapsedTimer m_sessionTimer;
    QElapsedTimer m_timer;
    QFuture<void> m_ripFuture;
    QVariantList m_writtenFiles;
};