#pragma once

#include "LinuxSystemIntegration.h"

#include <QScopedPointer>

class SystemCommandRunner;

class CinnamonSystemIntegration : public LinuxSystemIntegration {
    Q_OBJECT
public:
    explicit CinnamonSystemIntegration(QObject *parent = nullptr);
    CinnamonSystemIntegration(SystemCommandRunner *runner, bool takeOwnership,
                             QObject *parent = nullptr);
    ~CinnamonSystemIntegration() override;

    void suppressAutoPlay() override;
    void restoreAutoPlay() override;
    bool ejectMedium(const QString &mountPointOrDevice) override; // NEU

private:
    QScopedPointer<SystemCommandRunner> m_ownedRunner;
    SystemCommandRunner *m_runner = nullptr;
    QString m_oldAutorunSetting;
    bool m_changed = false;
    bool m_restoreAttempted = false;
};