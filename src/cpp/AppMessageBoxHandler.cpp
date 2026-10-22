#include "AppMessageBoxHandler.h"
#include <QDebug>

AppMessageBoxHandler::AppMessageBoxHandler(QObject *parent) : QObject(parent) {}

void AppMessageBoxHandler::enqueueDialog(const QString &title, const QString &message, int warningLevel, bool showCancel, DialogAction actionType) {
    DialogRequest req{title, message, warningLevel, showCancel, actionType};

    if (!m_isShowing) {
        showNextDialog(req);
    } else {
        m_dialogQueue.enqueue(req);
        qDebug() << qPrintable(tr("[AppMessageBoxHandler] Dialog in Warteschlange eingereiht. Größe: %1").arg(m_dialogQueue.size()));
    }
}

void AppMessageBoxHandler::showNextDialog(const DialogRequest &req) {
    m_isShowing = true;
    m_currentAction = req.actionType;

    // UI-Dialog-Signal abfeuern
    emit showAppDialogRequest(req.title, req.message, req.warningLevel, req.showCancel);
}

void AppMessageBoxHandler::handleResponse(bool accepted) {
    DialogAction finishedAction = m_currentAction;
    m_currentAction = DialogAction::None;

    // Aktion an die zuständige Systemkomponente melden
    if (finishedAction != DialogAction::None) {
        emit dialogActionConfirmed(finishedAction, accepted);
    }

    // Nächsten Dialog aus der Warteschlange holen oder Status zurücksetzen
    if (!m_dialogQueue.isEmpty()) {
        DialogRequest nextReq = m_dialogQueue.dequeue();
        qDebug() << qPrintable(tr("[AppMessageBoxHandler] Nächsten Dialog aus Queue geladen. Verbleibend: %1").arg(m_dialogQueue.size()));
        showNextDialog(nextReq);
    } else {
        m_isShowing = false;
    }
}