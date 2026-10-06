import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: buttonBar
    Layout.fillWidth: true
    Layout.preferredHeight: 34
    color: "#161c2b"
    border.color: "#2f4268"
    border.width: 1
    radius: 2

    property var buttonsModel: []
    property bool showStandardButtons: true
    property bool showOkButton: true
    property bool showCancelButton: true
    property string okButtonText: "OK"
    property string cancelButtonText: "Abbrechen"

    signal okClicked()
    signal cancelClicked()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        spacing: 8

        // 1. Linksbündige Custom-Buttons (ohne Spacer davor)
        RowLayout {
            Layout.alignment: Qt.AlignVCenter
            spacing: 6

            Repeater {
                model: buttonBar.buttonsModel
                delegate: Loader {
                    Layout.alignment: Qt.AlignVCenter
                    sourceComponent: modelData.isUpDownGroup ? upDownComponent : standardCustomBtnComponent

                    Component {
                        id: upDownComponent
                        Column {
                            spacing: 2
                            Button {
                                id: btnUp
                                width: 26; height: 12
                                contentItem: Text { text: "▲"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.pixelSize: 9 }
                                background: Rectangle { color: btnUp.pressed ? "#090d14" : "#1b2436"; border.color: colNeonCyan; border.width: 1; radius: 2 }
                                onClicked: modelData.onUpClicked()
                            }
                            Button {
                                id: btnDown
                                width: 26; height: 12
                                contentItem: Text { text: "▼"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.pixelSize: 9 }
                                background: Rectangle { color: btnDown.pressed ? "#090d14" : "#1b2436"; border.color: colNeonCyan; border.width: 1; radius: 2 }
                                onClicked: modelData.onDownClicked()
                            }
                        }
                    }

                    Component {
                        id: standardCustomBtnComponent
                        Button {
                            id: customBtn
                            Layout.preferredWidth: modelData.width || 90
                            Layout.preferredHeight: 26
                            implicitHeight: 26

                            contentItem: Text {
                                text: modelData.text || ""
                                color: colNeonCyan
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                font.bold: true
                                font.pixelSize: 11
                            }
                            background: Rectangle {
                                anchors.fill: parent
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 2
                                color: customBtn.pressed ? "#090d14" : "#1b2436"
                            }
                            onClicked: {
                                if (modelData.onClicked && typeof modelData.onClicked === "function") {
                                    modelData.onClicked();
                                }
                            }
                        }
                    }                }
            }
        }

        // 2. Flexibler Spacer schiebt Standard-Buttons nach rechts
        Item { Layout.fillWidth: true }

        // 3. Standard-Template Buttons (Rechtsbündig)
        RowLayout {
            id: standardButtonsLayout
            spacing: 8
            visible: buttonBar.showStandardButtons
            Layout.alignment: Qt.AlignVCenter

            Button {
                id: btnOkTemplate
                visible: buttonBar.showOkButton
                Layout.preferredWidth: 90
                Layout.preferredHeight: 26

                contentItem: Text {
                    text: buttonBar.okButtonText
                    color: colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                    font.pixelSize: 11
                }

                background: Rectangle {
                    border.color: colNeonCyan
                    border.width: 1
                    radius: 2
                    color: btnOkTemplate.pressed ? "#090d14" : "#1b2436"
                }

                onClicked: buttonBar.okClicked()
            }

            Button {
                id: btnCancelTemplate
                visible: buttonBar.showCancelButton
                Layout.preferredWidth: 90
                Layout.preferredHeight: 26

                contentItem: Text {
                    text: buttonBar.cancelButtonText
                    color: colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                    font.pixelSize: 11
                }

                background: Rectangle {
                    border.color: colNeonCyan
                    border.width: 1
                    radius: 2
                    color: btnCancelTemplate.pressed ? "#090d14" : "#1b2436"
                }

                onClicked: buttonBar.cancelClicked()
            }
        }
    }
}