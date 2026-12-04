#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include "DriveManager.h"
#include "RipJob.h"
#include "../cpp/metadata/MetadataTypes.h"

class MediaDisc : public QObject {
    Q_OBJECT
    Q_PROPERTY(int discIndex READ discIndex WRITE setDiscIndex)
    Q_PROPERTY(QString discTitle READ discTitle WRITE setDiscTitle)
public:
    explicit MediaDisc(int discIndex, DriveManager *driveManager, QObject *parent = nullptr);
    ~MediaDisc() override {
        qDeleteAll(m_jobs);
        m_jobs.clear();
    }

    int discIndex() const { return m_discIndex; }
    void setDiscIndex(int index) { m_discIndex = index; }

    QString discTitle() const { return m_discTitle; }
    void setDiscTitle(const QString &title) { m_discTitle = title; }

    DriveManager* driveManager() const { return m_driveManager; }

    QList<RipJob*> jobs() const { return m_jobs; }

    void applyMetadata(const MediaMetadata &metadata);

    void setJobs(const QList<RipJob*> &jobs) {
        qDeleteAll(m_jobs);
        m_jobs = jobs;
        emit discDataUpdated();
    }

signals:
    void discDataUpdated();

private:
    int m_discIndex;
    DriveManager *m_driveManager = nullptr;
    QString m_discTitle;
    MediaMetadata m_metadata;
    QList<RipJob*> m_jobs;
};