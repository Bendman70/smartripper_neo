#include "WindowController.h"
#include <QQuickWindow>

WindowController::WindowController(QObject *parent) : QObject(parent) {}

void WindowController::minimize(QWindow *win) {
    if (win) {
        win->showMinimized();
    }
}

void WindowController::toggleMaximize(QWindow *win) {
    if (win) {
        if (win->visibility() == QWindow::Maximized) {
            win->showNormal();
        } else {
            win->showMaximized();
        }
    }
}

bool WindowController::isMaximized(QWindow *win) const {
    if (win) {
        return win->visibility() == QWindow::Maximized;
    }
    return false;
}

void WindowController::closeApp() {
    QCoreApplication::quit();
}