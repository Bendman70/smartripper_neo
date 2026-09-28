#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "Backend.h"
#include "TitleTreeModel.h"
#include "ChapterModel.h"
#include "CombinedStreamModel.h"
#include "FilterManager.h"
#include "LanguageUtils.h"
#include "DvdAnalyzer.h"

Backend::Backend(QObject *parent)
    : QObject(parent), strDvdTitle("Keine DVD geladen") {

    m_titleModel = new TitleTreeModel(this);
    m_chapterModel = new ChapterModel(this);
    m_streamModel = new CombinedStreamModel(this);
    m_filterManager = new FilterManager(this);
}

void Backend::parseDvdMetadata(const QString &mountPath) {
    emit appendToConsole("[INFO] Starte IFO-Analyse für Pfad: " + mountPath);
}

QAbstractListModel* Backend::titleModel() const {
    return m_titleModel;
}

ChapterModel* Backend::chapterModel() const {
    return m_chapterModel;
}

CombinedStreamModel* Backend::combinedStreamModel() const {
    return m_streamModel;
}

QString Backend::getDvdTitle() const {
    return strDvdTitle;
}

QString Backend::getSystemMountPoint() {
    return m_dvdReader.getSystemMountPoint();
}

bool Backend::openAndParseDvd(const QString &strDevicePath) {
    m_dvdTitles.clear();

    QString mountPath = m_dvdReader.resolveDvdPath(strDevicePath);
    parseDvdMetadata(mountPath);

    // Komplettes Parsing an die neue DvdReader-Klasse delegieren
    bool success = m_dvdReader.openAndParseDvd(strDevicePath, m_dvdTitles, strDvdTitle);

    if (!success) {
        emit dvdTitleChanged();
        return false;
    }

    updateTreeModelNodes();
    emit dvdTitleChanged();

    // Analyse und initiale Feature-Auswahl
    DvdAnalyzer::OperationMode detectedMode = DvdAnalyzer::determineOperationMode(m_dvdTitles);
    setOperationMode(static_cast<int>(detectedMode));

    if (detectedMode == DvdAnalyzer::ModeMovie) {
        DvdAnalyzer::MainFeature mainFeature = DvdAnalyzer::findBestMainFeature(m_dvdTitles);
        selectTitleOrAngle(mainFeature.titleNumber, mainFeature.pgcNumber, mainFeature.angleNumber);
    }
    else if (detectedMode == DvdAnalyzer::ModeSeries) {
        DvdAnalyzer::MainFeature firstEpisode = DvdAnalyzer::findFirstSeriesEpisode(m_dvdTitles);
        selectTitleOrAngle(firstEpisode.titleNumber, firstEpisode.pgcNumber, firstEpisode.angleNumber);
    }

    // Gespeichertes Standard-Profil aus der Settings-DB anwenden
    applyDefaultProfile();

    return true;
}

void Backend::selectTitleOrAngle(int titleIndex, int pgcIndex, int angleIndex) {
    qDebug() << "Ausgewählt - Title:" << titleIndex << "PGC:" << pgcIndex << "Angle:" << angleIndex;

    QVector<ChapterItem> targetChapters;

    auto titleIt = std::find_if(m_dvdTitles.begin(), m_dvdTitles.end(), [titleIndex](const TitleItem &t) {
        return t.titleNumber == titleIndex;
    });

    if (titleIt != m_dvdTitles.end()) {
        auto pgcIt = std::find_if(titleIt->pgcs.begin(), titleIt->pgcs.end(), [pgcIndex](const ProgramChainItem &p) {
            return p.pgcNumber == pgcIndex;
        });

        if (pgcIt != titleIt->pgcs.end()) {
            int targetAngle = (angleIndex > 0) ? angleIndex : 1;
            auto angleIt = std::find_if(pgcIt->angles.begin(), pgcIt->angles.end(), [targetAngle](const AngleItem &a) {
                return a.angleNumber == targetAngle;
            });

            if (angleIt == pgcIt->angles.end() && !pgcIt->angles.isEmpty()) {
                angleIt = pgcIt->angles.begin();
            }

            if (angleIt != pgcIt->angles.end()) {
                for (const auto &chap : angleIt->chapters) {
                    ChapterItem item;
                    item.chapterNumber = chap.chapterNumber;
                    item.duration = chap.duration;
                    item.isChecked = true;
                    targetChapters.append(item);
                }
                loadStreamsForAngle(*angleIt);
            }
        }
    }

    if (m_chapterModel) {
        m_chapterModel->setChapters(targetChapters);
    }

    emit requestTreeSelection(titleIndex, pgcIndex, angleIndex);
}

void Backend::loadStreamsForAngle(const AngleItem &angleItem) {
    m_combinedStreams.clear();

    // A) Video-Stream
    m_combinedStreams.append(CombinedStreamItem{
        true, "VIDEO", "Main", "Video", "MPEG-2 (720x576)", "16:9", "", false, 0, "", ""
    });

    // B) Audio-Spuren
    for (int i = 0; i < angleItem.audioStreams.size(); ++i) {
        const auto &audio = angleItem.audioStreams[i];
        QString streamIdHex = QString("0x8%1").arg(audio.streamId, 1, 16, QChar('0')).toUpper();

        QByteArray codeBytes(audio.languageCode, 2);
        QString langCode = QString::fromLatin1(codeBytes).trimmed().toLower();
        if (langCode.isEmpty()) langCode = "de";
        QString langName = LanguageUtils::getLanguageName(langCode);

        QString audioTypeStr = "AC3(" + QString::number(audio.channels) + "Ch)";

        m_combinedStreams.append(CombinedStreamItem{
            (i == 0), "AUDIO", streamIdHex, langName, audioTypeStr, QString("%1 Hz").arg(audio.sampleRate), "", false, i, "", ""
        });
    }

    // C) Untertitel-Spuren
    for (int i = 0; i < angleItem.subtitleStreams.size(); ++i) {
        const auto &sub = angleItem.subtitleStreams[i];
        QString streamIdHex = QString("0x2%1").arg(sub.streamId, 1, 16, QChar('0')).toUpper();

        QByteArray codeBytes(sub.languageCode, 2);
        QString langCode = QString::fromLatin1(codeBytes).trimmed().toLower();
        if (langCode.isEmpty()) langCode = "de";
        QString langName = LanguageUtils::getLanguageName(langCode);

        m_combinedStreams.append(CombinedStreamItem{
            false, "SUB", streamIdHex, langName, "Untertitel", "", "", false, i, "", ""
        });
    }

    if (m_streamModel) {
        m_streamModel->setStreams(m_combinedStreams);
    }
    emit combinedStreamModelChanged();
}

void Backend::applyDefaultProfile() {
    QJsonObject profile = CodecManager::loadProfileFromSettings();
    if (profile.isEmpty()) return;

    QJsonArray langPriority = profile["language_priority"].toArray();

    for (auto &stream : m_combinedStreams) {
        if (stream.streamType == "VIDEO") {
            stream.isChecked = true;
            stream.codecSummary = "libx264 [Profil]";
        }
        else if (stream.streamType == "AUDIO") {
            bool match = false;
            for (const auto &lang : langPriority) {
                if (stream.langName.toLower().contains(lang.toString().toLower())) {
                    match = true;
                    break;
                }
            }
            stream.isChecked = match;
            if (match) {
                stream.codecSummary = "aac [192k]";
            }
        }
    }

    if (m_streamModel) {
        m_streamModel->setStreams(m_combinedStreams);
    }
    emit combinedStreamModelChanged();
}

void Backend::updateTreeModelNodes() {
    QVector<TitleTreeNode> nodes;

    int totalTitles = m_dvdTitles.size();
    for (int t = 0; t < totalTitles; ++t) {
        const auto &title = m_dvdTitles[t];
        int tIdx = t + 1;

        bool hasPgs = !title.pgcs.isEmpty();
        bool isLastTitle = (t == totalTitles - 1);

        nodes.append({
            QString("Title %1").arg(tIdx),
            title.sizeInfo,
            0, true, hasPgs, true, false, isLastTitle,
            tIdx, -1, -1
        });

        int totalPgcs = title.pgcs.size();
        for (int p = 0; p < totalPgcs; ++p) {
            const auto &pgc = title.pgcs[p];
            int pIdx = p + 1;

            bool hasAngles = !pgc.angles.isEmpty();
            bool isLastPgc = (p == totalPgcs - 1);

            nodes.append({
                QString("Program Chain %1").arg(pIdx),
                "",
                1, false, hasAngles, true, false, isLastPgc,
                tIdx, pIdx, -1
            });

            int totalAngles = pgc.angles.size();
            for (int a = 0; a < totalAngles; ++a) {
                const auto &angle = pgc.angles[a];
                int aIdx = a + 1;
                bool isLastAngle = (a == totalAngles - 1);

                nodes.append({
                    QString("Angle %1").arg(aIdx),
                    angle.duration,
                    2, false, false, true, false, isLastAngle,
                    tIdx, pIdx, aIdx
                });
            }
        }
    }

    auto *treeModel = qobject_cast<TitleTreeModel*>(m_titleModel);
    if (treeModel) {
        treeModel->setSourceNodes(nodes);
    }
}

void Backend::setOperationMode(int mode) {
    m_operationMode = mode;
}

// --- Filter-Delegationen ---
void Backend::selectStreamForFilters(int index) {
    if (m_streamModel) {
        m_streamModel->selectStream(index);
        m_combinedStreams = m_streamModel->streams();
    }
    if (index >= 0 && index < m_combinedStreams.size() && m_filterManager) {
        m_filterManager->setActiveStream(index, m_combinedStreams[index].streamType);
    }
}

void Backend::prepareFilterOptionsForActiveStream() {
    if (m_filterManager) m_filterManager->prepareOptions();
}

void Backend::addFilterToActiveStream(const QString &filterId) {
    if (m_filterManager) m_filterManager->addFilter(filterId);
}

void Backend::removeSelectedFilter(int filterIndex) {
    if (m_filterManager) m_filterManager->removeFilter(filterIndex);
}

QString Backend::buildCompleteFilterGraph() {
    QStringList graphSegments;
    for (int i = 0; i < m_combinedStreams.size(); ++i) {
        const auto &stream = m_combinedStreams[i];
        if (!stream.isChecked) continue;

        QString segment;
        if (stream.streamType == "VIDEO") {
            segment = m_filterManager->generateFilterGraphSegment(i, "[0:v:0]", "[v_out]");
        } else if (stream.streamType == "AUDIO") {
            segment = m_filterManager->generateFilterGraphSegment(i, QString("[0:a:%1]").arg(stream.originalIndex), QString("[a_out%1]").arg(i));
        }
        if (!segment.isEmpty()) graphSegments.append(segment);
    }
    return graphSegments.join(";");
}

// --- Codec-Delegationen ---
void Backend::selectStreamForCodec(int index) {
    m_activeCodecStreamIndex = index;
}

void Backend::prepareCodecOptionsForActiveStream() {
    // Hier Codec-Optionen vorbereiten
}

void Backend::removeCodecForActiveStream() {
    if (m_activeCodecStreamIndex >= 0 && m_activeCodecStreamIndex < m_combinedStreams.size()) {
        m_combinedStreams[m_activeCodecStreamIndex].codecSummary = "";
        if (m_streamModel) {
            m_streamModel->setStreams(m_combinedStreams);
        }
        emit combinedStreamModelChanged();
    }
}

FilterManager* Backend::filterManager() const {
    return m_filterManager;
}

CodecManager* Backend::codecManager() const {
    return m_codecManager;
}