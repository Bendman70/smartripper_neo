import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: pnlConsole

    // Öffentliche Funktion, die von außen aufgerufen werden kann
    function appendLog(message) {
        txtConsole.text += "\n" + message;
        // Automatisch an das Ende scrollen, falls gewünscht
        scrollView.flickableItem.contentY = scrollView.flickableItem.contentHeight - scrollView.flickableItem.height
    }

    // Eigenschaft zum Einklappen (kann von außen gesteuert werden)
    property bool isCollapsed: true

    Layout.fillWidth: true
    // Wenn eingeklappt, nur die Höhe des Headers (z.B. 28px), sonst flexibel oder fix
    Layout.preferredHeight: isCollapsed ? 28 : 150
    Behavior on Layout.preferredHeight { NumberAnimation { duration: 150 } }

    radius: uiRadius
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    // Rahmen
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 4

        RowLayout {
            Layout.fillWidth: true

            Text {
                text: "Console & Output"
                color: colNeonCyan
                font.pixelSize: 12
                font.bold: true
                Layout.fillWidth: true
            }

            Button {
                id: btnToggleConsole
                Layout.preferredWidth: 24
                Layout.preferredHeight: 20
                contentItem: Text {
                    text: pnlConsole.isCollapsed ? "▲" : "▼"
                    color: colTextLight
                    font.pixelSize: 10
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: "#1b2436"
                    border.color: colNeonBlue
                    border.width: 1
                    radius: 2
                }
                onClicked: pnlConsole.isCollapsed = !pnlConsole.isCollapsed
            }
        }

        // Inhalt der Konsole (nur sichtbar, wenn nicht eingeklappt)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 4
            visible: !pnlConsole.isCollapsed

            // Textfeld / Ausgabe für Logs
            ScrollView {
                id: logScrollView
                Layout.fillWidth: true
                Layout.fillHeight: true

                TextArea {
                    id: txtConsole
                    readOnly: true
                    text: "[Info] System bereit...\n[Info] Warte auf DVD-Pfad..."
                    color: colTextLight
                    font.family: "Monospace"
                    font.pixelSize: 11
                    background: Rectangle {
                        color: "#05070a"
                        border.color: colNeonBlue
                        border.width: 1
                        radius: uiRadius
                    }
                }
            }

            // Kommando-Eingabezeile unten in der Konsole
            RowLayout {
                Layout.fillWidth: true
                spacing: 4

                TextField {
                    id: cmdInputField
                    Layout.fillWidth: true
                    placeholderText: "Befehl eingeben..."
                    color: colTextLight
                    font.family: "Monospace"
                    font.pixelSize: 11
                    background: Rectangle {
                        color: "#05070a"
                        border.color: colNeonBlue
                        border.width: 1
                        radius: uiRadius
                    }
                }

                Button {
                    id: btnSendCmd
                    Layout.preferredWidth: 60
                    Layout.preferredHeight: 26
                    contentItem: Text {
                        text: "Send"
                        color: colTextLight
                        font.pixelSize: 11
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: btnSendCmd.pressed ? "#090d14" : "#1b2436"
                        border.color: colNeonCyan
                        border.width: 1
                        radius: uiRadius
                    }
                }
            }
        }
    }
}