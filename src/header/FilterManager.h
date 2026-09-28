#ifndef FILTERMANAGER_H
#define FILTERMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QMap>

class FilterManager : public QObject {
    Q_OBJECT
public:
    explicit FilterManager(QObject *parent = nullptr);

    /**
     * Setzt den aktuell aktiven Stream (für den Filter bearbeitet werden).
     */
    void setActiveStream(int streamIndex, const QString &streamType);

    /**
     * Bereitet verfügbare Filteroptionen für den aktiven Stream vor.
     */
    void prepareOptions();

    /**
     * Fügt einen Filter (z. B. "scale", "crop", "volume") zum aktiven Stream hinzu.
     */
    void addFilter(const QString &filterId);

    /**
     * Entfernt einen Filter anhand seines Index aus der aktiven Kette.
     */
    void removeFilter(int filterIndex);

    /**
     * Generiert den FFmpeg-Filtergraphen-Segment für einen bestimmten Stream.
     * Beispiel: "[0:v:0]scale=1280:720[v_out]"
     */
    QString generateFilterGraphSegment(int streamIndex, const QString &inLabel, const QString &outLabel) const;

private:
    int m_activeStreamIndex = -1;
    QString m_activeStreamType;

    // Speichert eine Liste von aktiven Filter-IDs pro Stream-Index
    QMap<int, QStringList> m_streamFilters;
};

#endif // FILTERMANAGER_H