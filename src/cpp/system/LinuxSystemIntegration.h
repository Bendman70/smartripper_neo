#pragma once

#include "SystemIntegration.h"

class LinuxSystemIntegration : public SystemIntegration {
    Q_OBJECT
public:
    explicit LinuxSystemIntegration(QObject *parent = nullptr);
    ~LinuxSystemIntegration() override = default;

    // Allgemeine Linux-Methoden falls nötig
};