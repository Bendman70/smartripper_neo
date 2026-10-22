#pragma once
#include <QObject>
#include <QString>

class TitleNode : public QObject {
    Q_OBJECT
    Q_PROPERTY(int titleIndex READ titleIndex CONSTANT)
    Q_PROPERTY(int pgcIndex READ pgcIndex CONSTANT)
    Q_PROPERTY(int angleCount READ angleCount CONSTANT)
    Q_PROPERTY(QString duration READ duration CONSTANT)
    Q_PROPERTY(QString titleName READ titleName CONSTANT)
    Q_PROPERTY(QString displayText READ displayText CONSTANT)
    Q_PROPERTY(int indent READ indent CONSTANT)
    Q_PROPERTY(bool hasChildren READ hasChildren CONSTANT)
    Q_PROPERTY(bool isExpanded READ isExpanded CONSTANT)
    Q_PROPERTY(bool isSelected READ isSelected CONSTANT)
    Q_PROPERTY(bool isBold READ isBold CONSTANT)
    Q_PROPERTY(bool isVisible READ isVisible CONSTANT)

public:
    TitleNode(int titleIndex, int pgcIndex, int angleCount, const QString &duration, const QString &titleName, QObject *parent = nullptr);

    int titleIndex() const { return m_titleIndex; }
    int pgcIndex() const { return m_pgcIndex; }
    int angleCount() const { return m_angleCount; }
    QString duration() const { return m_duration; }
    QString titleName() const { return m_titleName; }
    QString displayText() const { return m_displayText; }

    int indent() const { return m_indent; }
    bool hasChildren() const { return m_hasChildren; }
    bool isExpanded() const { return m_isExpanded; }
    bool isSelected() const { return m_isSelected; }
    bool isBold() const { return m_isHeader; }
    bool isVisible() const { return m_isVisible; }

    void setIsSelected(bool sel) { m_isSelected = sel; }
    void setExpanded(bool exp) { m_isExpanded = exp; }
    void setIsHeader(bool h) { m_isHeader = h; }
    void setIndent(int indent) { m_indent = indent; }       // NEU
    void setHasChildren(bool has) { m_hasChildren = has; } // NEU
    void setTitleName(const QString &name);
    void setIsVisible(bool v) { m_isVisible = v; }

private:
    int m_titleIndex = 0;
    int m_pgcIndex = 0;
    int m_angleCount = 1;
    QString m_duration;
    QString m_titleName;
    QString m_displayText;
    int m_indent = 0;                                      // NEU
    bool m_hasChildren = false;
    bool m_isExpanded = true;
    bool m_isSelected = false;
    bool m_isHeader = false;
    bool m_isVisible = true;
};