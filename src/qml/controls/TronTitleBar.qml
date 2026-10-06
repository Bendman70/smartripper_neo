import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: titleBar
    Layout.fillWidth: true
    implicitHeight: 32
    color: "#0f1420"
    border.width: 0

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    property string titleText: ""
    property var dragTarget: null
    property bool showAsWindow: false
    property bool showCloseButton: true
    property bool isMaximized: false

    signal minimizeClicked()
    signal maximizeClicked()
    signal closeClicked()

    // Native, absolut flackerfreie Fenster-Verschiebung über das Betriebssystem
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton

        onPressed: (mouse) => {
            if (mouse.button === Qt.LeftButton) {
                if (titleBar.dragTarget) {
                    // Unterstützt sowohl Window als auch Popup/Dialog via startSystemMove()
                    if (typeof titleBar.dragTarget.startSystemMove === "function") {
                        titleBar.dragTarget.startSystemMove();
                    }
                } else {
                    var dlg = titleBar.parent;
                    while (dlg && !dlg.hasOwnProperty("close")) {
                        dlg = dlg.parent;
                    }
                    if (dlg && typeof dlg.startSystemMove === "function") {
                        dlg.startSystemMove();
                    }
                }
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 6
        spacing: 6
        z: 1 // Hält die Buttons klickbar über der MouseArea

        Text {
            Layout.fillWidth: true
            text: titleBar.titleText.toUpperCase()
            color: colNeonCyan
            font.bold: true
            font.pixelSize: 12
            font.letterSpacing: 1.2
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
        }

        // Window-Controls (Minimieren, Maximieren)
        RowLayout {
            visible: titleBar.showAsWindow
            spacing: 4
            Layout.alignment: Text.AlignVCenter

            Button {
                id: minBtn
                Layout.preferredWidth: 26
                Layout.preferredHeight: 22
                contentItem: Text { text: "—"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true; font.pixelSize: 10 }
                background: Rectangle { color: minBtn.pressed ? "#090d14" : "#1b2436"; border.color: colNeonCyan; border.width: 1; radius: 2 }
                onClicked: titleBar.minimizeClicked()
            }

            Button {
                id: maxBtn
                Layout.preferredWidth: 26
                Layout.preferredHeight: 22
                contentItem: Text { text: titleBar.isMaximized ? "❐" : "□"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.pixelSize: 10 }
                background: Rectangle { color: maxBtn.pressed ? "#090d14" : "#1b2436"; border.color: colNeonCyan; border.width: 1; radius: 2 }
                onClicked: titleBar.maximizeClicked()
            }
        }

        // Separater Schließen-Button (wird für Dialoge über showCloseButton gesteuert)
        Button {
            id: closeBtn
            visible: titleBar.showAsWindow || titleBar.showCloseButton
            Layout.preferredWidth: 26
            Layout.preferredHeight: 22
            Layout.alignment: Text.AlignVCenter
            contentItem: Text { text: "✕"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true; font.pixelSize: 10 }
            background: Rectangle { color: closeBtn.pressed ? "#501010" : "#2b1616"; border.color: "#ff3333"; border.width: 1; radius: 2 }
            onClicked: titleBar.closeClicked()
        }
    }
}