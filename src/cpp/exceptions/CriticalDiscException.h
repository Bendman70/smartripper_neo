#pragma once

#include "SmartripperException.h"

class CriticalDiscException : public SmartripperException {
public:
    explicit CriticalDiscException(const QString &message)
        : SmartripperException(QString("[Hardware-Fehler] %1").arg(message)) {}
};