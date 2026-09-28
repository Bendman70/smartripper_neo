#pragma once

#include <QObject>
#include <QWindow>
#include <QCoreApplication>

class WindowController : public QObject {
    Q_OBJECT

public:
    explicit WindowController(QObject *parent = nullptr);

    Q_INVOKABLE void minimize(QWindow *win);
    Q_INVOKABLE void toggleMaximize(QWindow *win);
    Q_INVOKABLE bool isMaximized(QWindow *win) const;
    Q_INVOKABLE void closeApp();
};