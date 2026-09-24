import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: filterChooseDialog
    width: 300
    height: 350
    modal: true
    focus: true
    padding: 0
    anchors.centerIn: parent

    // Cyberpunk-Hintergrund und Rahmen
    background: Rectangle {
        anchors.fill: parent
        color: "#090c12"
        border.color: colNeonCyan
        border.width: 1
        radius: uiRadius

        // Dezenter oberer Glanzstrich
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: 1
            color: "#2f4268"
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 8

        // Titelzeile
        Text {
            text: "Filter hinzufügen"
            color: colNeonCyan
            font.bold: true
            font.pixelSize: 12
        }

        // Trenner
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: "#2f4268"
        }

        // Liste der verfügbaren Filter (vom Backend bereitgestellt)
        ListView {
            id: lvAvailableFilters
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2
            model: dvdReaderBackend && dvdReaderBackend.filterManager ? dvdReaderBackend.filterManager.availableFilterOptions : null

            delegate: Rectangle {
                required property int index
                required property string filterId
                required property string filterDisplayName

                width: lvAvailableFilters.width
                height: 30
                color: mouseAreaFilter.containsMouse ? "#1e3a5f" : "#0c121d"
                radius: 2

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    text: filterDisplayName
                    color: colTextLight
                    font.pixelSize: 11
                }

                MouseArea {
                    id: mouseAreaFilter
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        if (dvdReaderBackend) {
                            dvdReaderBackend.addFilterToActiveStream(filterId);
                        }
                        filterChooseDialog.close();
                    }
                }
            }
        }

        // Untere Leiste mit Abbrechen-Button
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: 8

            Button {
                text: "Abbrechen"
                Layout.preferredHeight: 26
                onClicked: filterChooseDialog.close()
            }
        }
    }
}