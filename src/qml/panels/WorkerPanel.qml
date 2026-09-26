import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../dialogs"

Rectangle {
    id: pnlWorker
    Layout.fillWidth: true
    Layout.fillHeight: true
    radius: uiRadius

    property int currentTab: 0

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
        target: dvdReaderBackend

        function onRequestTreeSelection(titleIndex, pgcIndex, angleIndex) {
            if (dvdReaderBackend && dvdReaderBackend.titleModel) {
                dvdReaderBackend.titleModel.selectNodeByIndices(titleIndex, pgcIndex, angleIndex);
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 0

        // --- MANUELLE TAB-LEISTE ---
        Row {
            Layout.fillWidth: true
            Layout.preferredHeight: 30
            spacing: 5

            // TAB 1: Input / Titles
            Rectangle {
                width: 140
                height: 30
                color: currentTab === 0 ? "#05070a" : "#0f1420"
                topLeftRadius: 4; topRightRadius: 4

                Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: currentTab === 0 ? colNeonCyan : "#2f4268" }
                Rectangle { anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.left: parent.left; width: 1; color: currentTab === 0 ? colNeonCyan : "#2f4268" }
                Rectangle { anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.right: parent.right; width: 1; color: currentTab === 0 ? colNeonCyan : "#2f4268" }

                Text {
                    anchors.centerIn: parent
                    text: "Input / Titles"
                    color: currentTab === 0 ? colNeonCyan : colTextLight
                    font.bold: true
                    font.pixelSize: 11
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: currentTab = 0
                }
            }

            // TAB 2: Streams & Filter
            Rectangle {
                width: 140
                height: 30
                color: currentTab === 1 ? "#05070a" : "#0f1420"
                topLeftRadius: 4; topRightRadius: 4

                Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: currentTab === 1 ? colNeonCyan : "#2f4268" }
                Rectangle { anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.left: parent.left; width: 1; color: currentTab === 1 ? colNeonCyan : "#2f4268" }
                Rectangle { anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.right: parent.right; width: 1; color: currentTab === 1 ? colNeonCyan : "#2f4268" }

                Text {
                    anchors.centerIn: parent
                    text: "Streams & Filter"
                    color: currentTab === 1 ? colNeonCyan : colTextLight
                    font.bold: true
                    font.pixelSize: 11
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: currentTab = 1
                }
            }
        }

        // --- HAUPT-CONTAINER ---
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#05070a"
            radius: uiRadius
            z: 1

            Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: colNeonCyan }
            Rectangle { anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.left: parent.left; width: 1; color: colNeonCyan }
            Rectangle { anchors.top: parent.top; anchors.bottom: parent.bottom; anchors.right: parent.right; width: 1; color: colNeonCyan }
            Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; height: 1; color: colNeonCyan }

            StackLayout {
                id: workerStack
                anchors.fill: parent
                anchors.margins: 6
                currentIndex: currentTab

                // ==========================================
                // TAB 1: INPUT / TITLES
                // ==========================================
                SplitView {
                    id: splitViewInput
                    orientation: Qt.Horizontal
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    background: Rectangle { color: "transparent" }

                    // --- LINKE SEITE: SAUBERE LISTVIEW FÜR DEN BAUM ---
                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 200
                        Layout.fillHeight: true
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
                                model: dvdReaderBackend ? dvdReaderBackend.titleModel : null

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
                                                    if (dvdReaderBackend && dvdReaderBackend.titleModel) {
                                                        dvdReaderBackend.titleModel.toggleNode(index);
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
                                                return baseText + "  [" + dur + "]";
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
                                            if (dvdReaderBackend && dvdReaderBackend.titleModel) {
                                                dvdReaderBackend.titleModel.setSelectedNode(index);
                                                dvdReaderBackend.selectTitleOrAngle(model.titleIndex, model.pgcIndex, model.angleIndex);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // --- RECHTE SEITE: Kapitel-Auswahl ---
                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 150
                        Layout.fillHeight: true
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
                                spacing: 2

                                model: dvdReaderBackend ? dvdReaderBackend.chapterModel : null

                                delegate: Rectangle {
                                    width: chapterListView.width
                                    height: 26
                                    color: "#0c121d"
                                    radius: 2

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 4
                                        anchors.rightMargin: 4

                                        CheckBox {
                                            checked: model.isChecked
                                            onToggled: model.isChecked = checked
                                            Layout.preferredWidth: 24
                                        }
                                        Text {
                                            text: model.titleText
                                            color: colTextLight
                                            font.pixelSize: 11
                                            Layout.fillWidth: true
                                        }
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
                                    model: dvdReaderBackend ? dvdReaderBackend.combinedStreamModel : []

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
                                                if (dvdReaderBackend) {
                                                    dvdReaderBackend.selectStreamForFilters(index);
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
                            color: "transparent"

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 4
                                spacing: 4

                                // Zeile für Überschrift + Plus/Minus-Buttons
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

                                    // Plus-Button
                                    Button {
                                        text: "+"
                                        Layout.preferredWidth: 24
                                        Layout.preferredHeight: 20
                                        onClicked: {
                                            if (dvdReaderBackend) {
                                                dvdReaderBackend.prepareFilterOptionsForActiveStream();
                                            }
                                            filterDialog.open();
                                        }
                                    }

                                    // Minus-Button
                                    Button {
                                        text: "-"
                                        Layout.preferredWidth: 24
                                        Layout.preferredHeight: 20
                                        onClicked: {
                                            if (dvdReaderBackend) {
                                                dvdReaderBackend.removeSelectedFilter();
                                            }
                                        }
                                    }
                                }

                                // Listbox für die Filterkette des aktuell ausgewählten Streams
                                ListView {
                                    id: lvFilters
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    spacing: 2
                                    model: (dvdReaderBackend && dvdReaderBackend.filterManager) ? dvdReaderBackend.filterManager.activeFilterModel : null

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
            }
        }
    }
}