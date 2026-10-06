#pragma once

#include "SystemIntegration.h"

class WindowsSystemIntegration : public SystemIntegration {
    Q_OBJECT
public:
    explicit WindowsSystemIntegration(QObject *parent = nullptr);
    ~WindowsSystemIntegration() override;

    void suppressAutoPlay() override;
    void restoreAutoPlay() override;
};