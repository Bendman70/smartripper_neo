#pragma once

#include <stdexcept>
#include <QString>

class SmartripperException : public std::runtime_error {
public:
    explicit SmartripperException(const QString &message)
        : std::runtime_error(message.toStdString()), m_msg(message) {}

    virtual ~SmartripperException() noexcept = default;

    QString qMessage() const { return m_msg; }

private:
    QString m_msg;
};