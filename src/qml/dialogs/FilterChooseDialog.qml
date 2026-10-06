import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../controls"

TronDialog {
    id: filterChooseDialog
    width: 400
    height: 450

    titleText: "Filter Auswählen"

    showStandardButtons: true
    showCancelButton: true
    okButtonText: "OK"
    cancelButtonText: "ABBRECHEN"

    onOpened: {
        if (backend) {
            backend.prepareFilterOptionsForActiveStream();
        }
    }

    contentComponent: ColumnLayout {
        // WICHTIG: Kein anchors.fill: parent im contentComponent-Layout,
        // da der Loader den Platz bereits vorgibt!
        width: parent.width
        spacing: 12
        Layout.margins: 16

        Label {
            text: "Verfügbare Filter für den Stream:"
            color: colTextLight
            font.pixelSize: 12
            Layout.fillWidth: true
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 330
            color: "#10141e"
            border.color: "#2f4268"
            border.width: 1
            radius: 4
            clip: true

            ListView {
                id: lvAvailableFilters
                anchors.fill: parent
                anchors.margins: 4
                spacing: 1
                model: backend && backend.filterManager ? backend.filterManager.availableFilterOptions : null

                delegate: Rectangle {
                    width: lvAvailableFilters.width
                    height: 28
                    color: mouseAreaFilter.containsMouse ? "#1b2436" : "transparent"
                    radius: 2

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.leftMargin: 8
                        text: (modelData !== undefined && modelData.filterDisplayName) ? modelData.filterDisplayName : "Unbekannt"
                        color: "white"
                        font.pixelSize: 12
                    }

                    MouseArea {
                        id: mouseAreaFilter
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            if (backend && modelData) {
                                backend.addFilterToActiveStream(modelData.filterId);
                            }
                            filterChooseDialog.close();
                        }
                    }
                }
            }
        }
    }

    onOkClicked: {
        filterChooseDialog.close();
    }

    onCancelClicked: {
        filterChooseDialog.close();
    }
}