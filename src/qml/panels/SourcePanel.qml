import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../dialogs"

Rectangle {
    id: pnlSource
    signal reloadRequested(string strPath)
    signal ejectRequested(string path)
    Layout.fillWidth: true
    Layout.preferredHeight: 115
    radius: uiRadius

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    Component.onCompleted: {
        // Beim Start den echten Mountpoint vom Backend holen
        var currentMount = driveManager.getSystemMountPoint("/dev/sr0");
        if (currentMount !== "") {
            txtSource.text = currentMount; // z.B. /media/joern/HEISSER_DRAHT_DVD1
            // Direkt parsen, wenn gewünscht:
            dvdReaderBackend.openAndParseDvd(currentMount);
        } else {
            txtSource.text = ""; // Leer, wenn keine DVD eingelegt ist
        }
    }

    // Umlaufender Rahmen
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    // --- DIALOG ZUR LAUFWERKSAUSWAHL ---
    DriveSelectDialog {
        id: driveSelectDialog
        anchors.centerIn: parent
        onDriveSelected: (device, dvdName) => {
                             txtSource.text = device;
                             txtDVDName.text = dvdName;
                             driveManager.ejectDisk(device);
                             console.log("[Action] Laufwerk gewählt & Lade geöffnet: " + device);
                         }
    }

    FolderDialog {
        id: srcFileDialog
        title: "Source-Verzeichnis auswählen"
        onAccepted: {
            txtSource.text = srcFileDialog.selectedFolder.toString().replace("file://", "")
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        ColumnLayout {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: 6

            // 1. Zeile: DVD-Name
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "Name:"
                    color: colNeonCyan
                    font.pixelSize: 12
                    font.bold: true
                    Layout.preferredWidth: 55
                }

                TextField {
                    id: txtDVDName
                    Layout.fillWidth: true
                    text: dvdReaderBackend.dvdTitle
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

            // 2. Zeile: Source-Pfad
            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: "Source:"
                    color: colNeonCyan
                    font.pixelSize: 12
                    font.bold: true
                    Layout.preferredWidth: 55
                }

                TextField {
                    id: txtSource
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

                Button {
                    id: btnBrowseSrc
                    Layout.preferredWidth: 36
                    Layout.preferredHeight: 32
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
        }

        // Rechte Spalte: Eject / Reload Buttons
        ColumnLayout {
            spacing: 4
            Layout.alignment: Qt.AlignVCenter

            Button {
                id: btnEject
                Layout.preferredWidth: 80
                Layout.preferredHeight: 32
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

            Button {
                id: btnReload
                Layout.preferredWidth: 80
                Layout.preferredHeight: 32
                contentItem: Text { text: "reload"; color: colNeonCyan; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true }
                background: Rectangle {
                    border.color: colNeonCyan; border.width: 1; radius: uiRadius
                    color: btnReload.pressed ? "#090d14" : "#1b2436"
                    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnReload.pressed ? "#080b12" : "#3a4f78" }
                    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: btnReload.pressed ? "#3a4f78" : "#080b12" }
                }
                onClicked: {
                    // Löst das Signal aus, das in Main.qml abgefangen wird
                    pnlSource.reloadRequested(txtSource.text)
                }
            }
        }
    }
}
