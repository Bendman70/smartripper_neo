#ifndef BACKEND_H
#define BACKEND_H

#include <QObject>
#include <QVector>
#include <QAbstractListModel>
#include "DvdReader.h"
#include "CodecManager.h"
#include "FilterManager.h"
#include "CombinedStreamItem.h"
#include "CombinedStreamModel.h"
#include "TitleTreeModel.h"
#include "ChapterModel.h"

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString dvdTitle READ getDvdTitle NOTIFY dvdTitleChanged)
    Q_PROPERTY(QAbstractListModel* titleModel READ titleModel CONSTANT)
    Q_PROPERTY(ChapterModel* chapterModel READ chapterModel CONSTANT)
    Q_PROPERTY(CombinedStreamModel* combinedStreamModel READ combinedStreamModel NOTIFY combinedStreamModelChanged)
    Q_PROPERTY(FilterManager* filterManager READ filterManager CONSTANT)
    Q_PROPERTY(CodecManager* codecManager READ codecManager CONSTANT)

public:
    explicit Backend(QObject *parent = nullptr);

    QAbstractListModel* titleModel() const;
    ChapterModel* chapterModel() const;
    FilterManager* filterManager() const;
    CodecManager* codecManager() const;
    CombinedStreamModel* combinedStreamModel() const;

    QString getDvdTitle() const;

    // QML Invokables für DVD-Steuerung
    Q_INVOKABLE bool openAndParseDvd(const QString &strDevicePath);
    Q_INVOKABLE void selectTitleOrAngle(int titleIndex, int pgcIndex, int angleIndex);
    Q_INVOKABLE QString getSystemMountPoint();
    Q_INVOKABLE void parseDvdMetadata(const QString &mountPath);

    // QML Invokables für Filter-Workflow
    Q_INVOKABLE void selectStreamForFilters(int index);
    Q_INVOKABLE void prepareFilterOptionsForActiveStream();
    Q_INVOKABLE void addFilterToActiveStream(const QString &filterId);
    Q_INVOKABLE void removeSelectedFilter(int filterIndex);
    Q_INVOKABLE QString buildCompleteFilterGraph();

    // QML Invokables für Codec-Workflow
    Q_INVOKABLE void selectStreamForCodec(int index);
    Q_INVOKABLE void prepareCodecOptionsForActiveStream();
    Q_INVOKABLE void removeCodecForActiveStream();

signals:
    void dvdTitleChanged();
    void combinedStreamModelChanged();
    void requestTreeSelection(int titleIndex, int pgcIndex, int angleIndex);
    void appendToConsole(const QString &message);

private:
    void loadStreamsForAngle(const AngleItem &angleItem);
    void setOperationMode(int mode);
    void applyDefaultProfile();
    void updateTreeModelNodes();

    DvdReader m_dvdReader;
    QString strDvdTitle;
    int m_operationMode = 0;
    int m_activeCodecStreamIndex = -1;

    QVector<TitleItem> m_dvdTitles;
    QVector<CombinedStreamItem> m_combinedStreams; // Korrigierter Typ

    // Modelle
    TitleTreeModel *m_titleModel = nullptr;
    ChapterModel *m_chapterModel = nullptr;
    CombinedStreamModel *m_streamModel = nullptr;
    FilterManager *m_filterManager = nullptr;
    CodecManager *m_codecManager = nullptr;
};

#endif // BACKEND_H