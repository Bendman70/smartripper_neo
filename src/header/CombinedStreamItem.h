#pragma once

#include <QString>

struct CombinedStreamItem {
    bool isChecked;
    QString streamType;   // "VIDEO", "AUDIO", "SUB"
    QString streamId;     // z.B. "0x80", "0x20"
    QString langName;
    QString details1;
    QString details2;
    QString details3;
    bool isSelected;
    int originalIndex = -1;
};
