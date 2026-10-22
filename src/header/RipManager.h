#pragma once

#include <QObject>
#include <QString>
#include <QElapsedTimer>
#include <QFuture>
#include <atomic> // Wichtig für threadsichere Abbruch-Flags

class DriveManager;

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
    explicit RipManager(DriveManager *driveManager, QObject *parent = nullptr);
    ~RipManager(); // Expliziter Destruktor zur Verhinderung von Futex-Deadlocks

    RipManager& operator=(const RipManager&) = delete;

    bool isRipping() const;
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

public slots:
    void startRip(const QString &sourcePath, const QString &targetPath, const QString &dvdName);
    void cancelRip();

signals:
    void isRippingChanged();
    void progressChanged();
    void ripFinished(bool success, const QString &message);
    void writtenFilesModelChanged();
    void statsChanged();

    void threadFatalErrorOccurred(const QString &errorMessage);
    void threadDiscErrorOccurred(const QString &errorMessage);

private:
    qint64 calculateDirectorySize(const QString &path);
    bool copyDirectoryRecursive(const QString &sourceDir, const QString &targetDir);

    DriveManager *m_driveManager = nullptr;

    bool m_isRipping = false;
    std::atomic<bool> m_cancelRequested{false}; // Threadsicheres Abbruch-Flag
    qint64 m_bytesRead = 0;
    qint64 m_bytesTotal = 0;
    double m_bytesPerSecond = 0.0;
    quint64 m_inputBytes = 0;
    quint64 m_outputBytes = 0;
    QElapsedTimer m_sessionTimer;
    QString m_elapsedTimeStr = "00:00";
    QString m_remainingTimeStr = "--:--";
    double m_speedKbS = 0.0;
    double m_dvdSpeedMultiplier = 0.0;

    QElapsedTimer m_timer;
    qint64 m_lastBytesRead = 0;
    QFuture<void> m_ripFuture;
    QVariantList m_writtenFiles;
};