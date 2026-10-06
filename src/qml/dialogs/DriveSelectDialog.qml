import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: driveSelectDialog
    title: ""
    modal: true
    standardButtons: Dialog.NoButton

    parent: Overlay.overlay
    width: 400
    height: 280
    x: (parent.width - width) / 2
    y: (parent.height - height) / 2

    signal driveSelected(string device, string dvdName)

    ListModel {
        id: driveModel
        ListElement { device: "/dev/sr0"; dvdName: "MATRIX_RELOADED_DISC1" }
        ListElement { device: "/dev/sr1"; dvdName: "AVATAR_EXTENDED_CUT" }
    }

    background: Rectangle {
        color: "#0f1420"
        border.color: colNeonCyan
        border.width: 1
        radius: uiRadius

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#161c2b" }
            GradientStop { position: 1.0; color: "#090c12" }
        }
    }

    contentItem: Item {
        anchors.fill: parent

        ColumnLayout {
            spacing: 12
            anchors.fill: parent
            anchors.margins: 16

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 26
                color: "#161c2b"
                border.color: "#2f4268"
                border.width: 1
                radius: 2

                Text {
                    anchors.centerIn: parent
                    text: "DVD-LAUFWERK AUSWÄHLEN"
                    color: colNeonCyan
                    font.bold: true
                    font.pixelSize: 12
                    font.letterSpacing: 1.2
                }
            }

            Text {
                text: "Wähle ein verfügbares Laufwerk:"
                color: colTextLight
                font.pixelSize: 12
            }

            ListView {
                id: driveListView
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: driveModel
                clip: true
                spacing: 4

                delegate: Rectangle {
                    width: driveListView.width
                    height: 36
                    color: listViewMouse.containsMouse ? "#1b2436" : "#10141e"
                    border.color: driveRadio.checked ? colNeonCyan : "#2f4268"
                    border.width: 1
                    radius: uiRadius

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6

                        RadioButton {
                            id: driveRadio
                            checked: driveListView.currentIndex === index
                            onClicked: driveListView.currentIndex = index
                        }

                        Text {
                            text: model.device + " (" + model.dvdName + ")"
                            color: colTextLight
                            font.family: "Monospace"
                            font.pixelSize: 11
                            Layout.fillWidth: true
                        }
                    }

                    MouseArea {
                        id: listViewMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            driveListView.currentIndex = index
                            driveRadio.checked = true
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Item { Layout.fillWidth: true }

                Button {
                    id: btnOk
                    Layout.preferredWidth: 90
                    Layout.preferredHeight: 30
                    contentItem: Text {
                        text: "OK"
                        color: colNeonCyan
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.bold: true
                        font.pixelSize: 11
                    }
                    background: Rectangle {
                        border.color: colNeonCyan
                        border.width: 1
                        radius: uiRadius
                        color: btnOk.pressed ? "#090d14" : "#1b2436"
                    }
                    onClicked: {
                        if (driveModel.count > 0 && driveListView.currentIndex >= 0) {
                            var selectedItem = driveModel.get(driveListView.currentIndex);
                            driveSelectDialog.driveSelected(selectedItem.device, selectedItem.dvdName);
                        }
                        driveSelectDialog.close();
                    }
                }

                Button {
                    id: btnCancel
                    Layout.preferredWidth: 90
                    Layout.preferredHeight: 30
                    contentItem: Text {
                        text: "ABBRECHEN"
                        color: colNeonCyan
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.bold: true
                        font.pixelSize: 11
                    }
                    background: Rectangle {
                        border.color: colNeonCyan
                        border.width: 1
                        radius: uiRadius
                        color: btnCancel.pressed ? "#090d14" : "#1b2436"
                    }
                    onClicked: driveSelectDialog.close()
                }
            }
        }
    }
}