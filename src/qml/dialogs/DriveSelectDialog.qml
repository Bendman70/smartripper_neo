import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Dialog {
    id: driveSelectDialog
    title: "DVD-Laufwerk auswählen"
    standardButtons: Dialog.Ok | Dialog.Cancel
    width: 380
    height: 250

    // Signal, das die Auswahl nach außen gibt
    signal driveSelected(string device, string dvdName)

    ListModel {
        id: driveModel
        ListElement { device: "/dev/sr0"; dvdName: "MATRIX_RELOADED_DISC1" }
        ListElement { device: "/dev/sr1"; dvdName: "AVATAR_EXTENDED_CUT" }
    }

    contentItem: ColumnLayout {
        spacing: 8
        anchors.fill: parent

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

            delegate: Rectangle {
                width: driveListView.width
                height: 36
                color: listViewMouse.containsMouse ? "#222d42" : "#0d121d"
                border.color: driveRadio.checked ? colNeonCyan : "#25334d"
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
    }

    onAccepted: {
        if (driveModel.count > 0 && driveListView.currentIndex >= 0) {
            var selectedItem = driveModel.get(driveListView.currentIndex);
            driveSelected(selectedItem.device, selectedItem.dvdName);
        }
    }
}