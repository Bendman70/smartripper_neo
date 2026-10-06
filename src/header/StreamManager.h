#pragma once

#include <QObject>
#include "StreamItem.h"

class StreamManager : public QObject {
    Q_OBJECT

public:
    explicit StreamManager(QObject *parent = nullptr);

    // QML Invokables zur Steuerung
    Q_INVOKABLE void setStreamChecked(int streamIndex, bool checked);
    Q_INVOKABLE void setStreamCodec(int streamIndex, const QString &codecName);

private:
};