import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../controls"
import "../dialogs"

/**
 * @file ButtonbarPanel.qml
 * @brief Linke Seitenleiste zur globalen Steuerung der App.
 *
 * Enthält die Modus-Schalter (Film, Serie, Backup) und den Haupt-Start-Button.
 * Die Modus-Schalter lesen und schreiben direkt in das Property `backend.operationMode`.
 */
Rectangle {
    id: pnlButtonbar
    objectName: "buttonbarPanel"

    signal startRequested()
    signal cancelRequested() // <--- HIER ERGÄNZET

    property bool hasValidSource: (backend && backend.hasValidSource !== undefined) ? backend.hasValidSource : false
    property bool hasValidTarget: (backend && backend.hasValidTarget !== undefined) ? backend.hasValidTarget : false
    property var settingsDialog: null
    property bool isRipping: false
    property bool canStart: hasValidSource && hasValidTarget && !isRipping

    Layout.preferredHeight: 70
    radius: uiRadius

    // Dunkler Gradient-Hintergrund für den Tron-Look
    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    // Subtile Rahmen-Akzente
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    // Wasserzeichen-Logo im Hintergrund der Leiste
    Image {
        id: logoNeoWatermark
        anchors.centerIn: parent
        rotation: 90
        source: "../images/smartripper_neo.png"
        fillMode: Image.PreserveAspectFit
        width: 280
        opacity: 0.35
    }

    // ============================================================
    // DIALOGE FÜR IM-/EXPORT (Unsere eigenen Tron-File-Dialoge)
    // ============================================================
    TronFileDialog {
        id: loadSessionDialog
        title: "SESSION LADEN"
        isSaveMode: false
        nameFilters: ["*.xml"]
        currentFileName: ""

        // Nutzt den korrekten C++ Getter `getBaseWorkspacePath()`
        virtualRootFolder: {
            if (backend && backend.workspaceManager) {
                let path = backend.workspaceManager.getBaseWorkspacePath();
                return path !== "" ? ("file://" + path) : "";
            }
            return "";
        }

        onAccepted: (fileUrl) => {
                        if (backend) {
                            var success = backend.loadSessionFromFile(fileUrl);
                            if (success) {
                                console.log("[UI] Session erfolgreich geladen: " + fileUrl);
                                // UI-Refresh auslösen, damit sich alle Panels sofort aktualisieren
                                if (pnlSourceInstance) {
                                    pnlSourceInstance.visible = false;
                                    pnlSourceInstance.visible = true;
                                }
                            }
                        }
                    }
    }

    TronFileDialog {
        id: saveSessionDialog
        title: "SESSION SPEICHERN"
        isSaveMode: true
        nameFilters: ["*.xml"]

        virtualRootFolder: "" // Wird jetzt dynamisch vom Button gefüllt!

        onAccepted: (fileUrl) => {
                        if (backend) {
                            console.log("[UI] Speichern-Dialog bestätigt. URL: " + fileUrl);
                            backend.saveSessionToFile(String(fileUrl));

                            if (pnlSourceInstance && backend.mediaJobManager) {
                                pnlSourceInstance.seriesTitle = backend.mediaJobManager.dvdName;
                            }
                        }
                    }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        // ============================================================
        // PROJEKT-STEUERUNG
        // ============================================================
        Text {
            text: qsTr("Projekt:")
            color: colNeonCyan
            font.pixelSize: 13
            font.bold: true
        }

        Button {
            id: btnNewProject
            Layout.fillWidth: true
            Layout.preferredHeight: 36

            contentItem: Text {
                text: qsTr("Neu")
                color: colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnNewProject.pressed ? "#090d14" : "#1b2436"
            }
            onClicked: {
                if (backend) {
                    backend.createNewProject();
                }
            }
        }

        // TronDualSessionButton platziert unter dem NewProject Button
        TronDualSessionButton {
            id: btnSessionLoadSave
            Layout.fillWidth: true
            Layout.preferredHeight: 36

            onLoadClicked: {
                if (backend && backend.workspaceManager) {
                    let basePath = backend.workspaceManager.getBaseWorkspacePath();
                    loadSessionDialog.virtualRootFolder = (basePath !== "") ? ("file://" + basePath) : "";
                }
                loadSessionDialog.open()
            }

            // HIER DIE ÄNDERUNG:
            onSaveClicked: {
                if (backend && backend.workspaceManager) {
                    // Wir holen LIVE den Projektpfad, sobald der Button gedrückt wird!
                    let projectPath = backend.workspaceManager.getCurrentProjectWorkspacePath();
                    let basePath = backend.workspaceManager.getBaseWorkspacePath();

                    console.log("[UI DEBUG] Speichern geklickt!");
                    console.log("[UI DEBUG] Projekt-Pfad von C++ gemeldet: '" + projectPath + "'");

                    // Fallback auf Base-Path, falls der Projektpfad wider Erwarten doch leer ist
                    let finalPath = (projectPath && projectPath !== "") ? projectPath : basePath;

                    saveSessionDialog.virtualRootFolder = (finalPath !== "") ? ("file://" + finalPath) : "";
                }
                saveSessionDialog.open()
            }
        }

        Item { Layout.preferredHeight: 4 }

        Text {
            text: qsTr("Rip-Method:")
            color: colNeonCyan
            font.pixelSize: 13
            font.bold: true
        }

        // ============================================================
        // MODUS-STEUERUNG (Film / Serie / Backup)
        // ============================================================
        Button {
            id: btnMovie
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            enabled: backend ? !backend.modeLocked : true
            opacity: enabled ? 1.0 : 0.5
            property bool active: backend ? backend.operationMode === 0 : true

            contentItem: Text {
                text: qsTr("Movie")
                color: btnMovie.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: (backend && backend.modeLocked) ? "#555" : colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnMovie.active ? colNeonCyan : (btnMovie.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                if (backend && !backend.modeLocked) backend.setOperationMode(0);
            }
        }

        Button {
            id: btnSerie
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            enabled: backend ? !backend.modeLocked : true
            opacity: enabled ? 1.0 : 0.5
            property bool active: backend ? backend.operationMode === 1 : false

            contentItem: Text {
                text: qsTr("Serie")
                color: btnSerie.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: (backend && backend.modeLocked) ? "#555" : colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnSerie.active ? colNeonCyan : (btnSerie.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                if (backend && !backend.modeLocked) backend.setOperationMode(1);
            }
        }

        Button {
            id: btnBackup
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            enabled: backend ? !backend.modeLocked : true
            opacity: enabled ? 1.0 : 0.5
            property bool active: backend ? backend.operationMode === 2 : false

            contentItem: Text {
                text: qsTr("Backup")
                color: btnBackup.active ? colTextDark : colNeonCyan
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                font.bold: true
                font.pixelSize: 12
            }
            background: Rectangle {
                border.color: (backend && backend.modeLocked) ? "#555" : colNeonCyan
                border.width: 1
                radius: uiRadius
                color: btnBackup.active ? colNeonCyan : (btnBackup.pressed ? "#090d14" : "#1b2436")
            }
            onClicked: {
                if (backend && !backend.modeLocked) backend.setOperationMode(2);
            }
        }

        // ============================================================
        // START-BUTTON
        // ============================================================
        Button {
            id: btnStartRip
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            visible: true
            enabled: pnlButtonbar.canStart

            contentItem: Text {
                text: qsTr("START RIP")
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

        // ============================================================
        // OFFLINE-INDIKATOR
        // ============================================================
        Image {
            id: imgOfflineIndicator
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 75
            Layout.preferredHeight: 75
            source: "../images/wifi_offline.png"
            fillMode: Image.PreserveAspectFit
            visible: backend && !backend.isOnline

            ToolTip.visible: mouseAreaOffline.containsMouse
            ToolTip.text: qsTr("Keine Internetverbindung – Metadaten-Abfrage im Offline-Modus")

            MouseArea {
                id: mouseAreaOffline
                anchors.fill: parent
                hoverEnabled: true
            }
        }

        // ============================================================
        // EINSTELLUNGEN (SETTINGS)
        // ============================================================
        Button {
            id: btnSettings
            objectName: "settingsButton"
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            property bool active: false
            contentItem: Text {
                text: qsTr("Settings")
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
                if (pnlButtonbar.settingsDialog) {
                    pnlButtonbar.settingsDialog.open();
                    return;
                }

                var component = Qt.createComponent("../dialogs/SettingsDialog.qml");
                if (component.status === Component.Ready) {
                    var dialog = component.createObject(pnlButtonbar);
                    if (!dialog) {
                        console.log("Fehler beim Erzeugen des SettingsDialog:", component.errorString());
                        return;
                    }
                    pnlButtonbar.settingsDialog = dialog;
                    dialog.closed.connect(function() {
                        if (pnlButtonbar.settingsDialog === dialog) {
                            pnlButtonbar.settingsDialog = null;
                        }
                        dialog.destroy();
                    });
                    dialog.open();
                } else {
                    console.log("Fehler beim Laden des SettingsDialog:", component.errorString());
                }
            }
        }
    }
}