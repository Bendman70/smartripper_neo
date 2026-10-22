#pragma once

#include <QObject>
#include <QQueue>
#include <QString>
#include "DialogAction.h"

class AppMessageBoxHandler : public QObject {
    Q_OBJECT
public:
    explicit AppMessageBoxHandler(QObject *parent = nullptr);

    // Struktur für einen eingereihten Dialog
    struct DialogRequest {
        QString title;
        QString message;
        int warningLevel;
        bool showCancel;
        DialogAction actionType;
    };

    /// Fügt einen neuen Dialog zur Warteschlange hinzu oder zeigt ihn sofort an
    Q_INVOKABLE void enqueueDialog(const QString &title, const QString &message, int warningLevel, bool showCancel, DialogAction actionType);

    /// Verarbeitet die Antwort des aktuellen Dialogs (true = OK/Accepted, false = Cancel)
    Q_INVOKABLE void handleResponse(bool accepted);

signals:
    /// Signal an die UI (oder das Backend als Durchleiter), um den eigentlichen Dialog zu öffnen
    void showAppDialogRequest(const QString &title, const QString &message, int warningLevel, bool showCancel);

    /// Signal, das eine bestätigte Aktion an das System (z. B. Backend / Wächter) zurückmeldet
    void dialogActionConfirmed(DialogAction actionType, bool accepted);

private:
    void showNextDialog(const DialogRequest &req);

    QQueue<DialogRequest> m_dialogQueue;
    bool m_isShowing = false;
    DialogAction m_currentAction = DialogAction::None;
};