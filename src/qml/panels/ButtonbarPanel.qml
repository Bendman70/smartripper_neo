import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: pnlButtonbar

    signal startRequested()
    signal cancelRequested()

    property bool hasValidSource: false
    property bool hasValidTarget: false
    property bool isRipping: false
    property bool canStart: hasValidSource && hasValidTarget && !isRipping

    Layout.preferredHeight: 70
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

    Image {
        id: logoNeoWatermark
        anchors.centerIn: parent
        rotation: 90
        source: "../images/smartripper_neo.png"
        fillMode: Image.PreserveAspectFit
        width: 280
        opacity: 0.35
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        Text {
            text: "Rip-Method:"
            color: colNeonCyan
            font.pixelSize: 13
            font.bold: true
        }

        Button {
            id: btnMovie
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: backend ? backend.operationMode === 0 : true

            contentItem: Text {
                text: "Movie"
                color: btnMovie.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnMovie.active ? colNeonCyan : (btnMovie.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                if (backend) backend.setOperationMode(0);
            }
        }

        Button {
            id: btnSerie
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: backend ? backend.operationMode === 1 : false

            contentItem: Text {
                text: "Serie"
                color: btnSerie.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnSerie.active ? colNeonCyan : (btnSerie.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                if (backend) backend.setOperationMode(1);
            }
        }

        Button {
            id: btnBackup
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: backend ? backend.operationMode === 2 : false

            contentItem: Text {
                text: "Backup"
                color: btnBackup.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnBackup.active ? colNeonCyan : (btnBackup.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                if (backend) backend.setOperationMode(2);
            }
        }

        Button {
            id: btnStartRip
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            visible: true
            enabled: pnlButtonbar.canStart

            contentItem: Text {
                text: "START RIP"
                color: colTextDark
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnStartRip.pressed ? "#00b3cc" : colNeonCyan
            }

            onClicked: {
                pnlButtonbar.startRequested();
            }
        }

        Item { Layout.fillHeight: true }

        // --- OFFLINE-ICON ---
        Image {
            id: imgOfflineIndicator
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 75
            Layout.preferredHeight: 75
            source: "../images/wifi_offline.png"
            fillMode: Image.PreserveAspectFit
            visible: backend && !backend.isOnline

            ToolTip.visible: mouseAreaOffline.containsMouse
            ToolTip.text: "Keine Internetverbindung – Metadaten-Abfrage im Offline-Modus"

            MouseArea {
                id: mouseAreaOffline
                anchors.fill: parent
                hoverEnabled: true
            }
        }

        // --- SETTINGS BUTTON ---
        Button {
            id: btnSettings
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: false
            contentItem: Text {
                text: "Settings"
                color: btnSettings.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnSettings.active ? colNeonCyan : (btnSettings.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                var component = Qt.createComponent("../dialogs/SettingsDialog.qml");
                if (component.status === Component.Ready) {
                    var dialog = component.createObject(pnlButtonbar);
                    dialog.open();
                } else {
                    console.log("Fehler beim Laden des SettingsDialog:", component.errorString());
                }
            }
        }
    }
}