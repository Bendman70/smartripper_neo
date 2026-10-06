#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

class FilterItem : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString filterId READ filterId CONSTANT)
    Q_PROPERTY(QString displayName READ displayName CONSTANT)
    Q_PROPERTY(QVariantMap parameters READ parameters WRITE setParameters NOTIFY parametersChanged)

public:
    FilterItem(const QString &filterId, const QString &displayName, const QVariantMap &parameters = {}, QObject *parent = nullptr)
        : QObject(parent), m_filterId(filterId), m_displayName(displayName), m_parameters(parameters) {}

    QString filterId() const { return m_filterId; }
    QString displayName() const { return m_displayName; }

    QVariantMap parameters() const { return m_parameters; }
    void setParameters(const QVariantMap &params) {
        if (m_parameters != params) {
            m_parameters = params;
            emit parametersChanged();
        }
    }

signals:
    void parametersChanged();

private:
    QString m_filterId;
    QString m_displayName;
    QVariantMap m_parameters;
};