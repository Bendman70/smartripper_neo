#include "TitleNode.h"

TitleNode::TitleNode(int titleIndex, int pgcIndex, int angleCount, const QString &duration, const QString &name, QObject *parent)
    : QObject(parent), m_titleIndex(titleIndex), m_pgcIndex(pgcIndex), m_angleCount(angleCount),
    m_duration(duration), m_titleName(name), m_displayText(name) {}

void TitleNode::setTitleName(const QString &name) {
    m_titleName = name;
    m_displayText = name;
}