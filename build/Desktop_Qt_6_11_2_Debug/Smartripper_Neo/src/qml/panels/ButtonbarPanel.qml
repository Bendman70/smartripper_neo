import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: pnlButtonbar

    signal startRequested()
    signal cancelRequested()

    // Externe Eigenschaften zur Validierung der Voraussetzungen
    property bool hasValidSource: false
    property bool hasValidTarget: false
    property bool isRipping: false

    // Start-Button wird nur angezeigt, wenn Source & Target da sind und kein Rip läuft
    property bool canStart: hasValidSource && hasValidTarget && !isRipping

    Layout.preferredHeight: 70
    radius: uiRadius
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    // Umlaufender Rahmen (oben/links hell, unten/rechts dunkel)
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    // --- EINGETAGENES LOGO-BILD MIT "NEO" (90° gedreht, mittig) ---
    Image {
        id: logoNeoWatermark
        anchors.centerIn: parent
        rotation: 90
        source: "smartripper_neo.png"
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
            property bool active: true // Standardmäßig aktiv beim Start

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
                // ... (deine Rahmen-Rectangles bleiben wie sie sind) ...
            }
            onClicked: {
                btnMovie.active = true;
                btnSerie.active = false;
                btnBackup.active = false;
                backend.setOperationMode(0); // 0 = Movie-Modus
            }
        }

        Button {
            id: btnSerie
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: false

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
                // ... (Rahmen-Rectangles) ...
            }
            onClicked: {
                btnMovie.active = false;
                btnSerie.active = true;
                btnBackup.active = false;
                backend.setOperationMode(1); // 1 = Serien-Modus
            }
        }

        Button {
            id: btnBackup
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: false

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
                // ... (Rahmen-Rectangles) ...
            }
            onClicked: {
                btnMovie.active = false;
                btnSerie.active = false;
                btnBackup.active = true;
                backend.setOperationMode(2); // 2 = Backup-Modus
            }
        }
        // --- NEU: START BUTTON (Bedingt sichtbar, im gleichen Cyberpunk-Stil) ---
        Button {
            id: btnStartRip
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            visible: true //pnlButtonbar.canStart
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
                Rectangle {
                    anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1
                    color: btnStartRip.pressed ? "#008899" : "#80ffff"
                }
                Rectangle {
                    anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1
                    color: btnStartRip.pressed ? "#006673" : "#00b3cc"
                }
            }

            onClicked: {
                pnlButtonbar.startRequested();
            }
        }

        Item { Layout.fillHeight: true }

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
                Rectangle {
                    anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1
                    color: btnSettings.pressed ? "#080b12" : (btnSettings.active ? "#80ffff" : "#3a4f78")
                }
                Rectangle {
                    anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1
                    color: btnSettings.pressed ? "#3a4f78" : (btnSettings.active ? "#00b3cc" : "#080b12")
                }
            }
        }
    }
}