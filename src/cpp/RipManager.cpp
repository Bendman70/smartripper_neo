#include "RipManager.h"
#include <QDebug>
#include <QThread>
#include <QCoreApplication>

RipManager::RipManager(QObject *parent) : QObject(parent) {
}

bool RipManager::isRipping() const {
    return m_isRipping;
}

double RipManager::progressPercent() const {
    if (m_bytesTotal <= 0) return 0.0;
    return (static_cast<double>(m_bytesRead) / m_bytesTotal) * 100.0;
}

qint64 RipManager::bytesRead() const {
    return m_bytesRead;
}

qint64 RipManager::bytesTotal() const {
    return m_bytesTotal;
}

double RipManager::bytesPerSecond() const {
    return m_bytesPerSecond;
}

void RipManager::startRip(const QString &sourcePath, const QString &targetPath, const QString &dvdName) {
    if (m_isRipping) return;

    qDebug() << "[RipManager] Starte Rip von" << sourcePath << "nach" << targetPath << "mit Name:" << dvdName;

    m_isRipping = true;
    m_bytesRead = 0;
    m_bytesTotal = 4700000000; // Beispiel: 4.7 GB (DVD-Größe) als Platzhalter
    m_bytesPerSecond = 0.0;
    m_lastBytesRead = 0;

    emit isRippingChanged();
    emit progressChanged();

    m_timer.start();

    // Hier würde normalerweise der eigentliche Kopiervorgang (z.B. libdvdcss oder Dateikopie) laufen.
    // Für die Demonstration simulieren wir den Fortschritt asynchron:
    // (In einer echten App läuft das in einem Worker-Thread / QThread)

    // Beispiel-Simulation (kann später durch echte Daten ersetzt werden):
    // ...
}

void RipManager::cancelRip() {
    if (!m_isRipping) return;

    qDebug() << "[RipManager] Rip abgebrochen durch Benutzer.";
    m_isRipping = false;
    emit isRippingChanged();
    emit ripFinished(false, "Vorgang abgebrochen.");
}

void RipManager::updateProgress(qint64 current, qint64 total) {
    m_bytesRead = current;
    m_bytesTotal = total;

    qint64 elapsedMs = m_timer.elapsed();
    if (elapsedMs > 0) {
        // Berechne Bytes pro Sekunde
        qint64 bytesDelta = m_bytesRead - m_lastBytesRead;
        m_bytesPerSecond = (static_cast<double>(bytesDelta) * 1000.0) / elapsedMs;
    }
    m_timer.restart();
    m_lastBytesRead = m_bytesRead;

    emit progressChanged();
}