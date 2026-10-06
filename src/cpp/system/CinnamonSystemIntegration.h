#pragma once

#include "LinuxSystemIntegration.h"

class CinnamonSystemIntegration : public LinuxSystemIntegration {
    Q_OBJECT
public:
    explicit CinnamonSystemIntegration(QObject *parent = nullptr);
    ~CinnamonSystemIntegration() override;

    void suppressAutoPlay() override;
    void restoreAutoPlay() override;

private:
    QString m_oldAutorunSetting;
    bool fetchCurrentSetting();
};