#pragma once

#include <QObject>

class SystemIntegration : public QObject {
    Q_OBJECT
public:
    explicit SystemIntegration(QObject *parent = nullptr) : QObject(parent) {}
    ~SystemIntegration() override = default;

    virtual void suppressAutoPlay() = 0;
    virtual void restoreAutoPlay() = 0;

    // Factory-Methode zur Erstellung der passenden Plattform-Instanz
    static SystemIntegration* createInstance(QObject *parent = nullptr);
};