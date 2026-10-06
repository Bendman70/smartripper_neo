import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../dialogs"
import "../themes"
import "../controls"

Rectangle {
    id: pnlWorker
    Layout.fillWidth: true
    Layout.fillHeight: true
    radius: uiRadius

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    // Äußerer Cyberpunk-Rahmen
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    Connections {
        target: backend

        function onRequestTreeSelection(titleIndex, pgcIndex, angleIndex) {
            if (backend && backend.treeManager) {
                backend.treeManager.selectNodeByIndices(titleIndex, pgcIndex, angleIndex);
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 0

        // --- UNSER ZENTRALES TRON TAB CONTROL ---
        TronTabControl {
            id: workerTabControl
            Layout.fillWidth: true
            Layout.fillHeight: true
            tabTitles: ["Struktur & Kapitel", "Streams & Filter", "Streams & Codec", "Batch Verarbeitung"]

            // ==========================================
            // TAB 1: STRUKTUR & KAPITEL
            // ==========================================
            SplitView {
                id: splitViewInput
                orientation: Qt.Horizontal
                anchors.fill: parent

                // --- LINKE SEITE: SAUBERE LISTVIEW FÜR DEN BAUM ---
                Rectangle {
                    SplitView.preferredWidth: parent.width * 0.5
                    SplitView.minimumWidth: 200
                    SplitView.fillHeight: true
                    color: "transparent"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 4

                        Text {
                            text: "Title -> Program Chain -> Angle"
                            color: colNeonCyan
                            font.pixelSize: 11
                            font.bold: true
                        }

                        ListView {
                            id: treeListView
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 1
                            model: backend ? backend.treeManager : null

                            delegate: Rectangle {
                                width: treeListView.width
                                height: 22
                                color: model.isSelected ? "#1e3a5f" : (mouseArea.containsMouse ? "#162032" : "transparent")
                                radius: 2

                                Row {
                                    anchors.verticalCenter: parent.verticalCenter
                                    x: 4 + (model.indent * 18)
                                    spacing: 6

                                    Rectangle {
                                        width: 12
                                        height: 12
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: "#1a1a1a"
                                        border.color: "#777777"
                                        border.width: 1
                                        visible: model.hasChildren

                                        Text {
                                            anchors.centerIn: parent
                                            text: model.isExpanded ? "-" : "+"
                                            color: "#00ffcc"
                                            font.pixelSize: 9
                                            font.bold: true
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: {
                                                if (backend && backend.treeManager) {
                                                    backend.treeManager.toggleNode(index);
                                                }
                                            }
                                        }
                                    }

                                    Item {
                                        width: 12
                                        height: 12
                                        visible: !model.hasChildren
                                    }

                                    Text {
                                        text: {
                                            let baseText = model.displayText || "";
                                            let dur = model.duration;
                                            if (!dur || dur === "" || dur.startsWith("[VTS")) {
                                                return baseText;
                                            }
                                            return baseText + "  [" + dur + "]";
                                        }
                                        color: model.isSelected ? "#ffffff" : (model.isBold ? "#ffffff" : "#00ffcc")
                                        font.pixelSize: 11
                                        font.bold: model.isBold || model.isSelected
                                        font.family: "Monospace"
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }

                                MouseArea {
                                    id: mouseArea
                                    anchors.fill: parent
                                    z: -1
                                    hoverEnabled: true
                                    onClicked: {
                                        if (backend && backend.treeManager) {
                                            backend.treeManager.setSelectedNode(index);
                                            backend.selectTitleOrAngle(model.titleIndex, model.pgcIndex, model.angleIndex);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // --- RECHTE SEITE: KAPITEL-LISTBOX ---
                Rectangle {
                    SplitView.preferredWidth: parent.width * 0.5
                    SplitView.minimumWidth: 150
                    SplitView.fillHeight: true
                    color: "transparent"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 4

                        Text {
                            text: "-> Chapters"
                            color: colNeonCyan
                            font.pixelSize: 11
                            font.bold: true
                        }

                        ListView {
                            id: chapterListView
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 1

                            model: backend ? backend.chapterModel : null

                            delegate: Rectangle {
                                width: chapterListView.width
                                height: 22
                                color: chapterMouseArea.containsMouse ? "#162032" : "transparent"
                                radius: 2

                                Row {
                                    anchors.verticalCenter: parent.verticalCenter
                                    x: 8
                                    spacing: 6

                                    Text {
                                        text: model.titleText || ""
                                        color: "#00ffcc"
                                        font.pixelSize: 11
                                        font.family: "Monospace"
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }

                                MouseArea {
                                    id: chapterMouseArea
                                    anchors.fill: parent
                                    hoverEnabled: true
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 2: STREAMS & FILTER
            // ==========================================
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "transparent"

                SplitView {
                    id: streamsFilterSplitView
                    anchors.fill: parent
                    orientation: Qt.Horizontal

                    // --- LINKE SEITE: STREAMS ---
                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 200
                        SplitView.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 4

                            Text {
                                text: "Streams"
                                color: colNeonCyan
                                font.pixelSize: 11
                                font.bold: true
                            }

                            ListView {
                                id: lvStreams
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 2
                                model: backend ? backend.combinedStreamModel : []

                                delegate: Rectangle {
                                    width: lvStreams.width
                                    height: 28
                                    color: model.isSelected ? "#1e3a5f" : (mouseAreaStream.containsMouse ? "#162032" : "#0c121d")
                                    radius: 2

                                    MouseArea {
                                        id: mouseAreaStream
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        onClicked: {
                                            if (backend) {
                                                backend.selectStreamForFilters(index);
                                            }
                                        }
                                    }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 6
                                        anchors.rightMargin: 6
                                        spacing: 6

                                        CheckBox {
                                            checked: isChecked
                                            Layout.preferredWidth: 20
                                            onToggled: isChecked = checked
                                        }

                                        Text {
                                            text: "[" + streamType + "]"
                                            color: streamType === "VIDEO" ? "#2f80ed" : (streamType === "AUDIO" ? "#f2994a" : "#27ae60")
                                            font.pixelSize: 10
                                            font.bold: true
                                            Layout.preferredWidth: 45
                                        }

                                        Text {
                                            text: streamId
                                            color: colTextLight
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 35
                                        }

                                        Text {
                                            text: langName
                                            color: colTextLight
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 70
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            text: details1
                                            color: "#8fa3bf"
                                            font.pixelSize: 11
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            text: details2
                                            color: "#8fa3bf"
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 55
                                        }

                                        Text {
                                            text: details3
                                            color: "#8fa3bf"
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 45
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // --- RECHTE SEITE: FILTER ---
                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 200
                        SplitView.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true

                                Text {
                                    text: "Filter"
                                    color: colNeonCyan
                                    font.pixelSize: 11
                                    font.bold: true
                                    Layout.fillWidth: true
                                }
                                FilterChooseDialog {
                                    id: filterDialog
                                }

                                Button {
                                    text: "+"
                                    Layout.preferredWidth: 24
                                    Layout.preferredHeight: 20

                                    background: Rectangle {
                                        color: parent.hovered ? "#162032" : "#0c121d"
                                        border.color: colNeonCyan
                                        border.width: 1
                                        radius: 2
                                    }
                                    contentItem: Text {
                                        text: parent.text
                                        color: colNeonCyan
                                        font.pixelSize: 12
                                        font.bold: true
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    onClicked: {
                                        if (backend) {
                                            backend.prepareFilterOptionsForActiveStream();
                                        }
                                        filterDialog.open();
                                    }
                                }

                                Button {
                                    text: "-"
                                    Layout.preferredWidth: 24
                                    Layout.preferredHeight: 20

                                    background: Rectangle {
                                        color: parent.hovered ? "#162032" : "#0c121d"
                                        border.color: colNeonCyan
                                        border.width: 1
                                        radius: 2
                                    }
                                    contentItem: Text {
                                        text: parent.text
                                        color: colNeonCyan
                                        font.pixelSize: 12
                                        font.bold: true
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    onClicked: {
                                        if (backend) {
                                            backend.removeSelectedFilter();
                                        }
                                    }
                                }
                            }

                            ListView {
                                id: lvFilters
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 2
                                model: (backend && backend.filterManager) ? backend.filterManager.activeFilterModel : null

                                delegate: Rectangle {
                                    width: lvFilters.width
                                    height: 36
                                    color: "#0c121d"
                                    border.color: "#2f4268"
                                    border.width: 1
                                    radius: 2

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: 6

                                        Text {
                                            text: model.filterName
                                            color: "#ffffff"
                                            font.pixelSize: 11
                                            font.bold: true
                                            Layout.preferredWidth: 100
                                        }

                                        Text {
                                            text: model.filterConfigSummary
                                            color: "#9aa0a6"
                                            font.pixelSize: 10
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 3: STREAMS & CODEC
            // ==========================================
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "transparent"

                CodecChooseDialog {
                    id: codecDialog
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 4

                    Text {
                        text: "Ausgewählte Streams & Codec-Konfiguration"
                        color: colNeonCyan
                        font.pixelSize: 11
                        font.bold: true
                    }

                    ListView {
                        id: lvStreamsCodec
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: backend ? backend.combinedStreamModel : []

                        delegate: Rectangle {
                            visible: model.isChecked !== undefined ? model.isChecked : false
                            implicitWidth: lvStreamsCodec.width
                            implicitHeight: visible ? 28 : 0
                            color: mouseAreaCodec.containsMouse ? "#162032" : "#0c121d"
                            radius: 2

                            property int streamIndex: index

                            MouseArea {
                                id: mouseAreaCodec
                                anchors.fill: parent
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                hoverEnabled: true
                                onClicked: (mouse) => {
                                    if (backend) {
                                        backend.selectStreamForCodec(streamIndex);
                                    }
                                    if (mouse.button === Qt.RightButton) {
                                        codecContextMenu.popup();
                                    }
                                }
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 6
                                anchors.rightMargin: 6
                                spacing: 6

                                Text {
                                    text: "[" + streamType + "]"
                                    color: streamType === "VIDEO" ? "#2f80ed" : (streamType === "AUDIO" ? "#f2994a" : "#27ae60")
                                    font.pixelSize: 10
                                    font.bold: true
                                    Layout.preferredWidth: 45
                                }

                                Text {
                                    text: streamId
                                    color: colTextLight
                                    font.pixelSize: 11
                                    Layout.preferredWidth: 35
                                }

                                Text {
                                    text: langName
                                    color: colTextLight
                                    font.pixelSize: 11
                                    Layout.preferredWidth: 70
                                    elide: Text.ElideRight
                                }

                                Text {
                                    text: model.codecSummary || "Kein Codec gewählt"
                                    color: model.codecSummary ? "#00ffcc" : "#556677"
                                    font.pixelSize: 11
                                    font.bold: !!model.codecSummary
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                            }

                            Menu {
                                id: codecContextMenu

                                topPadding: 3
                                bottomPadding: 3
                                leftPadding: 2
                                rightPadding: 2

                                background: Rectangle {
                                    implicitWidth: 135
                                    color: "#0c121d"
                                    border.color: "#2f4268"
                                    border.width: 1
                                    radius: 3
                                }

                                MenuItem {
                                    id: item1
                                    implicitHeight: 24
                                    width: codecContextMenu.width - 4

                                    contentItem: Text {
                                        text: "Codec wählen"
                                        color: item1.highlighted ? "#ffffff" : colNeonCyan
                                        font.pixelSize: 11
                                        font.family: "Monospace"
                                        verticalAlignment: Text.AlignVCenter
                                        leftPadding: 10
                                        rightPadding: 10
                                    }

                                    background: Rectangle {
                                        anchors.fill: parent
                                        anchors.margins: 2
                                        color: item1.highlighted ? "#1e3a5f" : "transparent"
                                        radius: 2
                                    }

                                    onTriggered: {
                                        if (backend) {
                                            console.log("[WorkerPanel] CodecStream:", streamIndex);
                                            backend.selectStreamForCodec(streamIndex);
                                            backend.prepareCodecOptionsForActiveStream();
                                        }
                                        codecDialog.open();
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 4: BATCH VERARBEITUNG
            // ==========================================
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "transparent"

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true

                        Text {
                            text: "Media Job Queue"
                            color: colNeonCyan
                            font.pixelSize: 11
                            font.bold: true
                            Layout.fillWidth: true
                        }

                        Button {
                            text: "Start Queue"
                            Layout.preferredHeight: 24
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#0c121d"
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colNeonCyan
                                font.pixelSize: 11
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.startQueue();
                                }
                            }
                        }

                        Button {
                            text: "Pause"
                            Layout.preferredHeight: 24
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#0c121d"
                                border.color: "#2f4268"
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colTextLight
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.pauseQueue();
                                }
                            }
                        }

                        Button {
                            text: "Clear Finished"
                            Layout.preferredHeight: 24
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#0c121d"
                                border.color: "#2f4268"
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colTextLight
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.clearFinishedJobs();
                                }
                            }
                        }
                    }

                    ListView {
                        id: lvBatchJobs
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 2
                        model: (backend && backend.mediaJobManager) ? backend.mediaJobManager.jobModel : null

                        delegate: Rectangle {
                            width: lvBatchJobs.width
                            height: 32
                            color: "#0c121d"
                            border.color: "#2f4268"
                            border.width: 1
                            radius: 2

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 6
                                spacing: 8

                                Text {
                                    text: "[" + (model.jobStatus || "IDLE") + "]"
                                    color: model.jobStatus === "RUNNING" ? "#f2994a" : (model.jobStatus === "FINISHED" ? "#27ae60" : "#8fa3bf")
                                    font.pixelSize: 10
                                    font.bold: true
                                    Layout.preferredWidth: 65
                                }

                                Text {
                                    text: model.jobTitle || "Job"
                                    color: "#ffffff"
                                    font.pixelSize: 11
                                    Layout.preferredWidth: 120
                                    elide: Text.ElideRight
                                }

                                ProgressBar {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 8
                                    from: 0
                                    to: 100
                                    value: model.jobProgress || 0
                                }

                                Text {
                                    text: (model.jobProgress || 0) + "%"
                                    color: colTextLight
                                    font.pixelSize: 10
                                    Layout.preferredWidth: 35
                                    horizontalAlignment: Text.AlignRight
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}