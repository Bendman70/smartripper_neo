import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../themes"

Rectangle {
    id: root
    color: "transparent"

    // --- Konfigurierbare Properties (API des Controls) ---
    property alias model: listView.model
    property string headerText: ""
    property bool showCheckBoxes: false
    property bool multiSelect: false
    property int indentSize: 18 // Pixel pro Einrückungsebene
    property bool allowEditing: false // Erlaubt das Umbenennen von Einträgen
    property bool showEpisodeDetails: false // Aktiviert Laufzeitspalte und Vorschaubutton

    signal previewClicked(int discNumber, int episodeNumber)

    // Wiederverwendbares Edit-Popup im einheitlichen Cyberpunk-Design
    TronEditPopup {
        id: globalEditPopup
        onSaved: (newText) => {
            if (listView.model && listView.currentIndex >= 0) {
                var index = listView.currentIndex;
                if (typeof listView.model.renameNode === "function") {
                    listView.model.renameNode(index, newText);
                } else {
                    var item = listView.model[index];
                    if (item) {
                        item.titleName = newText;
                    }
                }
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        // Optionaler Header
        RowLayout {
            Layout.fillWidth: true
            visible: headerText !== ""
            Text {
                text: root.headerText
                color: colNeonCyan
                font.pixelSize: 11
                font.bold: true
                Layout.fillWidth: true
            }
        }

        // Die generalisierte ListView
        ListView {
            id: listView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 1

            delegate: Rectangle {
                id: delegateRoot
                width: listView.width
                implicitHeight: (model.isVisible !== undefined ? model.isVisible : true) ? 24 : 0
                visible: (model.isVisible !== undefined ? model.isVisible : true)

                color: model.isSelected ? "#1e3a5f" : (mouseArea.containsMouse ? "#162032" : "transparent")
                radius: 2
                opacity: (model.isEnabled !== undefined && !model.isEnabled) ? 0.4 : 1.0

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 4 + ((model.indent !== undefined ? model.indent : 0) * root.indentSize)
                    anchors.rightMargin: 6
                    spacing: 6

                    // Optionale Tron-Checkbox
                    CheckBox {
                        id: nodeCheckBox
                        visible: root.showCheckBoxes
                        checked: (model.isChecked !== undefined) ? model.isChecked : (model.isSelected !== undefined ? model.isSelected : false)
                        Layout.preferredWidth: visible ? 20 : 0

                        indicator: Rectangle {
                            implicitWidth: 14
                            implicitHeight: 14
                            color: "#0c121d"
                            border.color: nodeCheckBox.checked ? "#00ffcc" : "#2f4268"
                            border.width: 1
                            radius: 2

                            Rectangle {
                                width: 8
                                height: 8
                                anchors.centerIn: parent
                                color: "#00ffcc"
                                visible: nodeCheckBox.checked
                            }
                        }

                        onToggled: {
                            if (listView.model) {
                                if (typeof listView.model.setEpisodeChecked === "function") {
                                    listView.model.setEpisodeChecked(index, checked);
                                } else if (typeof listView.model.setSelectedNode === "function") {
                                    listView.model.setSelectedNode(index);
                                }
                            }
                        }
                    }

                    // Expand/Collapse Indikator (+ / -)
                    Rectangle {
                        width: 12
                        height: 12
                        color: "#1a1a1a"
                        border.color: "#777777"
                        border.width: 1
                        visible: model.hasChildren !== undefined ? model.hasChildren : false

                        Text {
                            anchors.centerIn: parent
                            text: (model.isExpanded !== undefined && model.isExpanded) ? "-" : "+"
                            color: "#00ffcc"
                            font.pixelSize: 9
                            font.bold: true
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: {
                                if (listView.model && typeof listView.model.toggleNode === "function") {
                                    listView.model.toggleNode(index);
                                }
                            }
                        }
                    }

                    Item {
                        width: 12
                        height: 12
                        visible: !(model.hasChildren) && root.showCheckBoxes
                    }

                    // Textinhalt (Titel)
                    Text {
                        text: model.displayText || model.titleName || ""
                        color: model.isSelected ? "#ffffff" : "#00ffcc"
                        font.pixelSize: 11
                        font.family: "Monospace"
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    // Optional: Zusätzliche Laufzeit-Spalte
                    Text {
                        visible: root.showEpisodeDetails
                        text: (model.startzeit && model.endZeit) ? (model.startzeit + " - " + model.endZeit) : (model.duration || "")
                        color: "#8fa3bf"
                        font.pixelSize: 10
                        font.family: "Monospace"
                        horizontalAlignment: Text.AlignHCenter
                        Layout.preferredWidth: 100
                    }

                    // Optional: Vorschaubutton am rechten Rand
                    Button {
                        text: "▶"
                        Layout.preferredWidth: 26
                        Layout.preferredHeight: 20
                        visible: root.showEpisodeDetails && model.episodeNumber !== undefined && model.episodeNumber > 0

                        background: Rectangle {
                            color: parent.hovered ? "#1e3a5f" : "#0c121d"
                            border.color: colNeonCyan
                            border.width: 1
                            radius: 2
                        }
                        contentItem: Text {
                            text: parent.text
                            color: colNeonCyan
                            font.pixelSize: 10
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: {
                            var discNum = model.discNumber !== undefined ? model.discNumber : 1;
                            var epNum = model.episodeNumber !== undefined ? model.episodeNumber : 0;
                            root.previewClicked(discNum, epNum);
                        }
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    z: -1
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    enabled: model.isEnabled !== undefined ? model.isEnabled : true

                    onClicked: (mouse) => {
                        listView.currentIndex = index;
                        if (mouse.button === Qt.LeftButton) {
                            if (listView.model && typeof listView.model.setSelectedNode === "function") {
                                listView.model.setSelectedNode(index);
                            }
                        } else if (mouse.button === Qt.RightButton && root.allowEditing && model.indent > 0) {
                            if (listView.model && typeof listView.model.setSelectedNode === "function") {
                                listView.model.setSelectedNode(index);
                            }
                            contextMenu.popup();
                        }
                    }

                    onDoubleClicked: {
                        listView.currentIndex = index;
                        if (root.allowEditing && model.indent > 0) {
                            globalEditPopup.fieldName = model.displayText ? "Eintrag" : "Episodentitel";
                            globalEditPopup.initialText = model.displayText || model.titleName || "";
                            globalEditPopup.open();
                        }
                    }
                }

                // Tron-Kontextmenü für das Umbenennen über das Popup
                Menu {
                    id: contextMenu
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
                        id: renameMenuItem
                        implicitHeight: 24
                        width: contextMenu.width - 4

                        contentItem: Text {
                            text: qsTr("Umbenennen")
                            color: renameMenuItem.highlighted ? "#ffffff" : colNeonCyan
                            font.pixelSize: 11
                            font.family: "Monospace"
                            verticalAlignment: Text.AlignVCenter
                            leftPadding: 10
                            rightPadding: 10
                        }

                        background: Rectangle {
                            anchors.fill: parent
                            anchors.margins: 2
                            color: renameMenuItem.highlighted ? "#1e3a5f" : "transparent"
                            radius: 2
                        }

                        onTriggered: {
                            globalEditPopup.fieldName = "Umbenennen";
                            globalEditPopup.initialText = model.displayText || model.titleName || "";
                            globalEditPopup.open();
                        }
                    }
                }
            }
        }
    }
}