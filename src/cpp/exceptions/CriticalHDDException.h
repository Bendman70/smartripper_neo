#pragma once

#include "SmartripperException.h"

class CriticalHDDException : public SmartripperException {
public:
    explicit CriticalHDDException(const QString &message)
        : SmartripperException(QString("[Festplatten-Fehler] %1").arg(message)) {}
};