import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../dialogs"
import "../controls"

Rectangle {
    id: pnlSource
    signal reloadRequested(string strPath)
    signal ejectRequested(string path)
    Layout.fillWidth: true
    Layout.preferredHeight: 95
    radius: uiRadius

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    Component.onCompleted: {
        var currentMount = backend.driveManager.getSystemMountPoint("/dev/sr0");
        if (currentMount !== "") {
            backend.reloadDvd();
        }
    }

    // Umlaufender Rahmen
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    DriveSelectDialog {
        id: driveSelectDialog
        anchors.centerIn: parent
        onDriveSelected: (device, dvdName) => {
                             backend.driveManager.ejectDisk(device);
                             console.log("[Action] Laufwerk gewählt & Lade geöffnet: " + device);
                         }
    }

    FolderDialog {
        id: srcFileDialog
        title: "Source-Verzeichnis auswählen"
        onAccepted: {}
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 5

        // Oben links: Label "Quelle"
        Text {
            text: "Quelle"
            color: colNeonCyan
            font.pixelSize: 11
            font.bold: true
            Layout.leftMargin: 2
        }

        // 1. Zeile: DVD-Name, Source-Pfad + Browse, Eject
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // DVD-Name (links)
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "Name:"
                    color: colNeonCyan
                    font.pixelSize: 12
                    font.bold: true
                    Layout.preferredWidth: 60
                }

                TextField {
                    id: txtDVDName
                    Layout.fillWidth: true
                    text: backend ? backend.dvdTitle : ""
                    readOnly: true
                    color: colNeonCyan
                    font.family: "Monospace"
                    font.bold: true
                    background: Rectangle {
                        color: "#05070a"
                        border.color: colNeonBlue
                        border.width: 1
                        radius: uiRadius
                    }
                }
            }

            // Source-Pfad (rechts daneben) mit btnBrowseSrc
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "Source:"
                    color: colNeonCyan
                    font.pixelSize: 12
                    font.bold: true
                    Layout.preferredWidth: 50
                }

                TextField {
                    id: txtSource
                    text: backend ? backend.dvdPath : ""
                    Layout.fillWidth: true
                    readOnly: true
                    color: colTextLight
                    font.family: "Monospace"
                    background: Rectangle {
                        color: "#05070a"
                        border.color: colNeonBlue
                        border.width: 1
                        radius: uiRadius
                    }
                }

                Button {
                    id: btnBrowseSrc
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 28
                    contentItem: Text { text: "📁"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    background: Rectangle {
                        border.color: colNeonCyan
                        border.width: 1
                        radius: uiRadius
                        color: btnBrowseSrc.pressed ? "#090d14" : "#1b2436"
                        Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnBrowseSrc.pressed ? "#080b12" : "#3a4f78" }
                        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnBrowseSrc.pressed ? "#3a4f78" : "#080b12" }
                    }
                    onClicked: srcFileDialog.open()
                }
            }

            // Eject-Button (ganz rechts in Zeile 1)
            Button {
                id: btnEject
                Layout.preferredWidth: 80
                Layout.preferredHeight: 28
                contentItem: Text { text: "eject"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true }
                background: Rectangle {
                    border.color: colNeonCyan; border.width: 1; radius: uiRadius
                    color: btnEject.pressed ? "#090d14" : "#1b2436"
                    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnEject.pressed ? "#080b12" : "#3a4f78" }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnEject.pressed ? "#3a4f78" : "#080b12" }
                }
                onClicked: {
                    if (txtSource.text.trim() === "") {
                        driveSelectDialog.open();
                    } else {
                        pnlSource.ejectRequested(txtSource.text)
                    }
                }
            }
        }

        // 2. Zeile: Titel, btnAdd, btnReload
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Titel (füllt den Platz bis btnAdd aus)
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "Titel:"
                    color: colNeonCyan
                    font.pixelSize: 12
                    font.bold: true
                    Layout.preferredWidth: 60
                }

                TextField {
                    id: txtTitle
                    Layout.fillWidth: true
                    color: colTextLight
                    font.family: "Monospace"
                    background: Rectangle {
                        color: "#05070a"
                        border.color: colNeonBlue
                        border.width: 1
                        radius: uiRadius
                    }
                }
            }

            // btnAdd
            Button {
                id: btnAdd
                Layout.preferredWidth: 80
                Layout.preferredHeight: 28
                enabled: txtTitle.text.trim().length > 0
                contentItem: Text {
                    text: "add"
                    color: btnAdd.enabled ? colNeonCyan : "#555753"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                }
                background: Rectangle {
                    border.color: btnAdd.enabled ? colNeonCyan : "#2e3436"
                    border.width: 1
                    radius: uiRadius
                    color: !btnAdd.enabled ? "#0a0e14" : (btnAdd.pressed ? "#090d14" : "#1b2436")
                    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnAdd.enabled ? (btnAdd.pressed ? "#080b12" : "#3a4f78") : "#1a1f24" }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnAdd.enabled ? (btnAdd.pressed ? "#3a4f78" : "#080b12") : "#1a1f24" }
                }
                onClicked: {
                    backend.addDisc(txtTitle.text.trim(), txtSource.text.trim());
                    ripDialog.open(); // Öffnet den modalen Dialog zentriert
                    console.log("[DEBUG] Ripping gestartet & Dialog geöffnet.");
                }            }

            // btnReload (ganz rechts in Zeile 2)
            Button {
                id: btnReload
                Layout.preferredWidth: 80
                Layout.preferredHeight: 28
                contentItem: Text { text: "reload"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true }
                background: Rectangle {
                    border.color: colNeonCyan; border.width: 1; radius: uiRadius
                    color: btnReload.pressed ? "#090d14" : "#1b2436"
                    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnReload.pressed ? "#080b12" : "#3a4f78" }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnReload.pressed ? "#3a4f78" : "#080b12" }
                }
                onClicked: {
                    var path = txtSource.text.trim();
                    backend.reloadDvd();
                    pnlSource.reloadRequested(path)
                }
            }
        }
    }
}