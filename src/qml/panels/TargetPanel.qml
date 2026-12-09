import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

Rectangle {
    id: pnlTarget
    objectName: "targetPanel"

    // Eigenschaft, um den Pfad nach außen hin verfügbar zu machen
    property alias targetText: targetField.text

    Component.onCompleted: {
        if (backend && backend.targetPath) {
            targetField.text = backend.targetPath
        }
    }

    Connections {
        target: backend
        function onTargetPathChanged() {
            if (backend && targetField.text !== backend.targetPath) {
                targetField.text = backend.targetPath
            }
        }
    }

    Layout.fillWidth: true
    Layout.preferredHeight: 110
    radius: uiRadius
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    FolderDialog {
        id: targetFileDialog
        title: "Zielverzeichnis auswählen"
        onAccepted: {
            var localPath = targetFileDialog.selectedFolder.toString().replace("file://", "")
            targetField.text = localPath
            if (backend) {
                backend.targetPath = localPath
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        Text {
            text: "Target"
            color: colNeonCyan
            font.pixelSize: 13
            font.bold: true
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            TextField {
                id: targetField
                Layout.fillWidth: true
                text: ""
                color: colTextLight
                font.family: "Monospace"
                background: Rectangle {
                    color: "#05070a"
                    border.color: colNeonBlue
                    border.width: 1
                    radius: uiRadius
                }
                onEditingFinished: {
                    if (backend) {
                        backend.targetPath = text
                    }
                }
            }

            Button {
                id: btnBrowseTarget
                Layout.preferredWidth: 36
                Layout.preferredHeight: 32
                contentItem: Text { text: "📁"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle {
                    border.color: colNeonCyan
                    border.width: 1
                    radius: uiRadius
                    color: btnBrowseTarget.pressed ? "#090d14" : "#1b2436"
                    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnBrowseTarget.pressed ? "#080b12" : "#3a4f78" }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnBrowseTarget.pressed ? "#3a4f78" : "#080b12" }
                }
                onReleased: targetFileDialog.open()
            }
        }
    }
}