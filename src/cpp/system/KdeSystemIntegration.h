#pragma once

#include "LinuxSystemIntegration.h"

class KdeSystemIntegration : public LinuxSystemIntegration {
    Q_OBJECT
public:
    explicit KdeSystemIntegration(QObject *parent = nullptr);
    ~KdeSystemIntegration() override;

    void suppressAutoPlay() override;
    void restoreAutoPlay() override;

private:
    QString m_oldAutoloadSetting;
    bool fetchCurrentSetting();
};