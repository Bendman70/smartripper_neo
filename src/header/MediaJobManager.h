#ifndef MEDIAJOBMANAGER_H
#define MEDIAJOBMANAGER_H

#include <QAbstractListModel>
#include <QList>
#include <QVariantMap>
#include "MediaDisc.h"
#include "DriveManager.h"
#include "MediaEpisodes.h"
#include "DvdReader.h"
#include "../cpp/metadata/MetadataTypes.h"

class MetadataAggregator;

class MediaJobManager : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QList<MediaDisc*> discs READ discs NOTIFY discsChanged)
    Q_PROPERTY(int activeDiscIndex READ activeDiscIndex WRITE setActiveDiscIndex NOTIFY activeDiscIndexChanged)
    Q_PROPERTY(QString dvdName READ dvdName WRITE setDvdName NOTIFY dvdNameChanged)
    Q_PROPERTY(MediaMetadata metadata READ metadata WRITE setMetadata NOTIFY metadataChanged)
    Q_PROPERTY(QList<MediaEpisodes*> mediaEpisodes READ mediaEpisodes NOTIFY mediaEpisodesChanged)
    Q_PROPERTY(int targetSeason READ targetSeason WRITE setTargetSeason NOTIFY targetSeasonChanged)
    Q_PROPERTY(bool canApplyManualAssignment READ canApplyManualAssignment NOTIFY episodesChanged)
    Q_PROPERTY(QAbstractItemModel* jobModel READ jobModel CONSTANT)

public:
    static MediaJobManager& instance() {
        static MediaJobManager _instance;
        return _instance;
    }

    MediaJobManager(const MediaJobManager&) = delete;
    MediaJobManager& operator=(const MediaJobManager&) = delete;
    MediaJobManager(MediaJobManager&&) = delete;
    MediaJobManager& operator=(MediaJobManager&&) = delete;

    enum JobRoles {
        TitleIndexRole = Qt::UserRole + 1,
        TitleNameRole,
        EstimatedSizeRole,
        SelectedForRipRole,
        JobStatusRole,
        JobTitleRole,
        JobProgressRole
    };

    ~MediaJobManager() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE MediaDisc* addDisc(int discIndex, DriveManager *driveManager);
    Q_INVOKABLE void removeDisc(int index);
    Q_INVOKABLE void clearAll();
    Q_INVOKABLE void setActiveDiscIndex(int index);
    Q_INVOKABLE MediaEpisodes* addEpisodes(int discIndex);
    Q_INVOKABLE MediaEpisodes* addEpisodes(int discIndex, int sourceTitleNumber, int sourcePgcNumber);
    MediaEpisodes* findEpisodes(int discIndex, int sourceTitleNumber, int sourcePgcNumber) const;
    Q_INVOKABLE void removeEpisodes(int index);
    QList<MediaEpisodes*> mediaEpisodes() const { return m_episodes; }
    QList<MediaEpisodes*> getEpisodes() const { return m_episodes; }

    // --- Mapping-Methoden für Baumknoten <-> Episoden ---
    Q_INVOKABLE QVariantMap findEpisodeForNode(int titleIndex, int pgcIndex, int angleIndex) const;
    Q_INVOKABLE QVariantMap findNodeForEpisode(int discNumber, int episodeNumber) const;
    Q_INVOKABLE void setRipJobSelected(int discNumber, int titleIndex, int chainIndex, bool selected);
    Q_INVOKABLE void setEpisodeSelectedStatus(int discNumber, int episodeNumber, bool selected);

    Q_INVOKABLE void enrichAndAssignEpisodesForTargetSeason(); // Episoden-Zuordnung & Abgleich

    Q_INVOKABLE QString exportStateToXml() const;
    Q_INVOKABLE bool importStateFromXml(const QString &xmlContent);
    Q_INVOKABLE bool allJobsDone() const;

    Q_INVOKABLE bool canApplyManualAssignment() const;
    Q_INVOKABLE void applyManualEpisodeSelection();
    Q_INVOKABLE QVariantMap getPreviewInfo(int discNumber, int episodeNumber) const;

    QList<MediaDisc*> discs() const { return m_discs; }
    QAbstractItemModel* jobModel() const { return m_jobModel; }
    int activeDiscIndex() const { return m_activeDiscIndex; }
    MediaDisc* activeDisc() const;

    QString dvdName() const { return m_dvdName; }
    void setDvdName(const QString &name);

    MediaMetadata metadata() const { return m_metadata; }
    void setMetadata(const MediaMetadata &metadata);

    int targetSeason() const { return m_targetSeason; }
    void setTargetSeason(int season);

    void setMetadataAggregator(MetadataAggregator *aggregator);
    MetadataAggregator* metadataAggregator() const { return m_metadataAggregator; }

public slots:
    // --- Empfängt den Baum nach erfolgreichem Rip vom RipManager ---
    void handleRipCompletedWithTree(bool success, const DvdDiscNode &discTree, int discIndex);

signals:
    void discsChanged();
    void activeDiscIndexChanged();
    void appendToConsole(const QString &message);
    void dvdNameChanged();
    void metadataChanged();
    void episodesChanged();
    void mediaEpisodesChanged();
    void targetSeasonChanged();

private:
    explicit MediaJobManager(QObject *parent = nullptr);

    QList<MediaDisc*> m_discs;
    QList<MediaEpisodes*> m_episodes;
    QAbstractItemModel* m_jobModel = nullptr;
    int m_activeDiscIndex = -1;
    QString m_dvdName;
    MediaMetadata m_metadata;
    int m_targetSeason = 1; // Standardmäßig Staffel 1
    MetadataAggregator *m_metadataAggregator = nullptr;
};

#endif // MEDIAJOBMANAGER_H