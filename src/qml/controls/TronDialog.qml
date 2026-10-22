import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: tronDialog
    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose

    // --- POSITIONIERUNG ---
    parent: Overlay.overlay
    property int mainTitleBarHeight: 32

    x: parent ? (parent.width - width) / 2 : 0
    y: mainTitleBarHeight

    // --- EINGANGS-ANIMATION ---
    enter: Transition {
        ParallelAnimation {
            NumberAnimation {
                property: "y"
                from: 0
                to: tronDialog.mainTitleBarHeight
                duration: 400
                easing.type: Easing.OutCubic
            }
            NumberAnimation {
                property: "opacity"
                from: 0.0
                to: 1.0
                duration: 350
            }
        }
    }

    // --- AUSGANGS-ANIMATION ---
    exit: Transition {
        ParallelAnimation {
            NumberAnimation {
                property: "y"
                from: tronDialog.mainTitleBarHeight
                to: 0
                duration: 300
                easing.type: Easing.InCubic
            }
            NumberAnimation {
                property: "opacity"
                from: 1.0
                to: 0.0
                duration: 250
            }
        }
    }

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
    signal closeRequested()

    background: Rectangle {
        // --- URSPRÜNGLICHER EXTREM DUNKLER ORANGE-LOOK ---
        color: "#2d1a08"
        border.color: "#cc5500"
        border.width: 1
        radius: uiRadius

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#3d220b" }
            GradientStop { position: 1.0; color: "#1d1004" }
        }

        // Innere Zierrahmen im orangen Ton
        Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#4a2500" }
        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#110902" }
    }

    contentItem: Item {
        anchors.fill: parent
        anchors.margins: 1

        ColumnLayout {
            anchors.fill: parent
            spacing: 2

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