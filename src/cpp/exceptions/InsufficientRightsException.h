#pragma once

#include "SmartripperException.h"

class InsufficientRightsException : public SmartripperException {
public:
    explicit InsufficientRightsException(const QString &message)
        : SmartripperException(message) {}

    ~InsufficientRightsException() noexcept override = default;
};