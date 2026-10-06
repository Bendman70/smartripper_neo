import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: tronDialog
    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose

    // Zentrierung beim Öffnen
    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? (parent.height - height) / 2 : 0

    property string titleText: ""

    // --- Content & Button Weiterleitungen ---
    property alias contentComponent: contentLoader.sourceComponent
    property alias buttonsModel: btnBar.buttonsModel
    property alias showStandardButtons: btnBar.showStandardButtons
    property alias showOkButton: btnBar.showOkButton
    property alias showCancelButton: btnBar.showCancelButton
    property alias okButtonText: btnBar.okButtonText
    property alias cancelButtonText: btnBar.cancelButtonText
    property alias showCloseButton: titleBar.showCloseButton

    signal okClicked()
    signal cancelClicked()
    signal closeRequested() // Generelles Signal für den Schließwunsch

    background: Rectangle {
        color: "#0f1420"
        border.color: colNeonCyan
        border.width: 1
        radius: uiRadius

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#161c2b" }
            GradientStop { position: 1.0; color: "#090c12" }
        }

        Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    }

    contentItem: Item {
        anchors.fill: parent
        anchors.margins: 1

        ColumnLayout {
            anchors.fill: parent
            spacing: 2

            // 1. Titelbar Control mit direktem Drag auf den Dialog und Koppelung an Cancel
            TronTitleBar {
                id: titleBar
                titleText: tronDialog.titleText
                dragTarget: tronDialog
                showAsWindow: false
                showCloseButton: tronDialog.showCancelButton

                onCloseClicked: {
                    tronDialog.cancelClicked();
                    tronDialog.closeRequested();
                }
            }

            // 2. Flexibler Inhaltsbereich
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: 4
                Layout.rightMargin: 4

                Loader {
                    id: contentLoader
                    anchors.fill: parent
                }
            }

            // 3. Buttonbar Control
            TronButtonBar {
                id: btnBar
                onOkClicked: tronDialog.okClicked()
                onCancelClicked: {
                    tronDialog.cancelClicked();
                    tronDialog.closeRequested();
                }
            }
        }
    }
}