#pragma once

#include <QObject>
#include <QString>
#include <QList>
#include "MediaStreamData.h"

/**
 * @brief Repräsentiert einen einzelnen, aus einer DVD-IFO geparsten Job-Eintrag als QObject.
 * Verwaltet Titel, Chains, Angles, Export-Pfade und die zugeordneten Medien-Streams.
 */
class RipJob : public QObject {
    Q_OBJECT
    Q_PROPERTY(int titleIndex READ titleIndex WRITE setTitleIndex NOTIFY titleIndexChanged)
    Q_PROPERTY(int chainIndex READ chainIndex WRITE setChainIndex NOTIFY chainIndexChanged)
    Q_PROPERTY(int angleIndex READ angleIndex WRITE setAngleIndex NOTIFY angleIndexChanged)
    Q_PROPERTY(QString titleName READ titleName WRITE setTitleName NOTIFY titleNameChanged)
    Q_PROPERTY(qint64 estimatedSize READ estimatedSize WRITE setEstimatedSize NOTIFY estimatedSizeChanged)
    Q_PROPERTY(bool selectedForRip READ isSelectedForRip WRITE setSelectedForRip NOTIFY selectedForRipChanged)
    Q_PROPERTY(bool exportedToTs READ isExportedToTs WRITE setExportedToTs NOTIFY exportedToTsChanged)
    Q_PROPERTY(QString exportPath READ exportPath WRITE setExportPath NOTIFY exportPathChanged)

public:
    explicit RipJob(int titleIdx, int chainIdx = 1, int angleIdx = 1, QObject *parent = nullptr);
    ~RipJob() override;

    // Getter
    int titleIndex() const { return m_titleIndex; }
    int chainIndex() const { return m_chainIndex; }
    int angleIndex() const { return m_angleIndex; }
    QString titleName() const { return m_titleName; }
    qint64 estimatedSize() const { return m_estimatedSize; }
    bool isSelectedForRip() const { return m_selectedForRip; }
    bool isExportedToTs() const { return m_exportedToTs; }
    QString exportPath() const { return m_exportPath; }
    QList<MediaStreamData*> streams() const { return m_streams; }

    // Setter
    void setTitleIndex(int idx);
    void setChainIndex(int idx);
    void setAngleIndex(int idx);
    void setTitleName(const QString &name);
    void setEstimatedSize(qint64 size);
    void setSelectedForRip(bool sel);
    void setExportedToTs(bool exp);
    void setExportPath(const QString &path);

    // Stream-Verwaltung
    void addStream(MediaStreamData *stream);
    void clearStreams();

signals:
    void titleIndexChanged();
    void chainIndexChanged();
    void angleIndexChanged();
    void titleNameChanged();
    void estimatedSizeChanged();
    void selectedForRipChanged();
    void exportedToTsChanged();
    void exportPathChanged();
    void streamsChanged();

private:
    int m_titleIndex;                   ///< Index des DVD-Titels (Title Number)
    int m_chainIndex = 1;               ///< Index der Program Chain innerhalb des Titels
    int m_angleIndex = 1;               ///< Index des Kamera-Winkels (Angle)
    QString m_titleName;                ///< Name oder Beschreibung des Titels inklusive Größeninfo
    qint64 m_estimatedSize = 0;         ///< Geschätzte Dateigröße in Bytes
    bool m_selectedForRip = true;       ///< Gibt an, ob dieser Eintrag für den Kopiervorgang ausgewählt ist
    bool m_exportedToTs = false;        ///< Gibt an, ob der PGC als *.ts File exportiert wurde
    QString m_exportPath;               ///< Pfad zur gerippten .ts-Datei
    QList<MediaStreamData*> m_streams;  ///< Liste der zugeordneten Medien-Streams
};