#pragma once

#include <QObject>
#include <QString>
#include <QElapsedTimer>

class RipManager : public QObject {
    Q_OBJECT

    // Properties für das QML-Binding
    Q_PROPERTY(bool isRipping READ isRipping NOTIFY isRippingChanged)
    Q_PROPERTY(double progressPercent READ progressPercent NOTIFY progressChanged)
    Q_PROPERTY(qint64 bytesRead READ bytesRead NOTIFY progressChanged)
    Q_PROPERTY(qint64 bytesTotal READ bytesTotal NOTIFY progressChanged)
    Q_PROPERTY(double bytesPerSecond READ bytesPerSecond NOTIFY progressChanged)

public:
    explicit RipManager(QObject *parent = nullptr);
    ~RipManager() = default;

    bool isRipping() const;
    double progressPercent() const;
    qint64 bytesRead() const;
    qint64 bytesTotal() const;
    double bytesPerSecond() const;

public slots:
    // Startet den Kopiervorgang
    void startRip(const QString &sourcePath, const QString &targetPath, const QString &dvdName);
    // Bricht den Vorgang ab
    void cancelRip();

signals:
    void isRippingChanged();
    void progressChanged();
    void ripFinished(bool success, const QString &message);

private:
    void updateProgress(qint64 current, qint64 total);

    bool m_isRipping = false;
    qint64 m_bytesRead = 0;
    qint64 m_bytesTotal = 0;
    double m_bytesPerSecond = 0.0;

    QElapsedTimer m_timer;
    qint64 m_lastBytesRead = 0;
};