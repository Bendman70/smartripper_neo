#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include "DvdReader.h"
#include "DvdAnalyzer.h"

/**
 * @class DriveManager
 * @brief Verwaltet ein einzelnes physisches oder virtuelles DVD-Laufwerk sowie Abbilder.
 */
class DriveManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(DvdReader* dvdReader READ dvdReader CONSTANT)
    Q_PROPERTY(QString mountPoint READ getSystemMountPoint NOTIFY mediaChanged)
    Q_PROPERTY(QString physicalDevicePath READ getPhysicalDrivePath NOTIFY mediaChanged)
    Q_PROPERTY(QString dvdTitle READ dvdTitle NOTIFY mediaChanged)
    Q_PROPERTY(int discIndex READ discIndex WRITE setDiscIndex NOTIFY discIndexChanged)

public:
    explicit DriveManager(const QString &devicePath = QString(), QObject *parent = nullptr);
    ~DriveManager() override = default;

    DriveManager(const DriveManager&) = delete;
    DriveManager& operator=(const DriveManager&) = delete;

    DvdReader* dvdReader() const { return m_dvdReader; }
    DvdDiscNode snapshotDiscTree() const;
    DvdAnalyzer* dvdAnalyzer() { return &m_analyzer; }
    DvdAnalyzer::OperationMode detectedMode() const { return m_detectedMode; }
    int seriesType() const { return m_seriesType; }
    QList<DvdAnalyzer::MainFeature> targetFeatures() const { return m_targetFeatures; }

    Q_INVOKABLE bool ejectDisk();
    Q_INVOKABLE QString getSystemMountPoint(const QString &devicePath = QString()) const;
    Q_INVOKABLE QString getPhysicalDrivePath() const;
    Q_INVOKABLE void setPhysicalDevicePath(const QString &path);
    Q_INVOKABLE QString dvdTitle() const { return m_dvdReader ? m_dvdReader->getDvdTitle() : QString(); }
    Q_INVOKABLE QString dvdPath() const;
    Q_INVOKABLE void reloadDvd();

    bool isReadyToRumble() const { return m_readyToRumble; }
    void setReadyToRumble(bool ready) {
        if (m_readyToRumble != ready) {
            m_readyToRumble = ready;
            if (!m_readyToRumble) {
                setDiscIndex(-1);
            }
            emit mediaChanged();
        }
    }

    int discIndex() const { return m_discIndex; }
    Q_INVOKABLE void setDiscIndex(int index);
    void detectIndexFromTitle(const QString &title);

signals:
    void mediaChanged();
    void discIndexChanged();
    void dvdParsed(const QString &title);

private:
    void resetDriveHardware();
    void runAnalysis(const DvdDiscNode &discTree);

    DvdReader *m_dvdReader = nullptr;
    DvdAnalyzer m_analyzer;
    QString m_physicalDevicePath;
    QString m_lastMountPoint;
    QTimer *m_pollTimer = nullptr;
    bool m_readyToRumble = false;
    int m_discIndex = -1;
    bool m_parseAttempted = false;

    DvdAnalyzer::OperationMode m_detectedMode = DvdAnalyzer::ModeMovie;
    int m_seriesType = 0;
    QList<DvdAnalyzer::MainFeature> m_targetFeatures;
};