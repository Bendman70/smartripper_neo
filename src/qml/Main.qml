import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "panels"
import "themes"
import "dialogs"
import "controls"

ApplicationWindow {
    id: mainWindow
    width: 1024
    height: 768
    visible: true
    title: "Smartripper Neo"

    // Rahmenloses Fenster aktivieren, damit die eigene Titelleiste greift
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.CustomizeWindowHint

    readonly property color colBackground: "#07090e"
    readonly property color colNeonCyan: "#00f0ff"
    readonly property color colNeonBlue: "#0077ff"
    readonly property color colTextLight: "#e0e6ed"
    readonly property color colTextDark: "#07090e"
    readonly property int uiBorderWidth: 1
    readonly property int uiRadius: 4

    color: colBackground

    // Benutzerdefinierte Titelleiste als offizieller Header des ApplicationWindows
    header: TronTitleBar {
        titleText: mainWindow.title
        dragTarget: mainWindow
        showAsWindow: true
        isMaximized: windowController ? windowController.isMaximized(mainWindow) : false

        onMinimizeClicked: if (windowController) windowController.minimize(mainWindow)
        onMaximizeClicked: if (windowController) windowController.toggleMaximize(mainWindow)
        onCloseClicked: if (windowController) windowController.closeApp()
    }

    // Verbindung für Konsolenausgaben vom C++ Backend zum ConsolePanel
    Connections {
        target: backend

        function onAppendToConsole(message) {
            pnlConsoleInstance.appendLog(message)
        }

        function onShowAppDialog(title, message, level, showCancel) {
                appMessageDialog.dialogTitle = title;
                appMessageDialog.message = message;
                appMessageDialog.warningLevel = level;
                appMessageDialog.showCancelButton = showCancel;
                appMessageDialog.open();
            }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        // ==========================================
        // 1. LINKE SEITE: MENÜLEISTE
        // ==========================================
        ButtonbarPanel {
            id: pnlButtonbar
            Layout.preferredWidth: 160
            Layout.fillHeight: true

            isRipping: ripManager.isRipping

            onStartRequested: {
                console.log("[Action] Starte Ripping-Vorgang...")
                ripManager.startRip(pnlSourceInstance.selectedSourcePath, pnlTargetInstance.selectedTargetPath, "DVD_NAME")
            }
            onCancelRequested: {
                console.log("[Action] Vorgang abgebrochen.")
                ripManager.cancelRip()
            }
        }

        // ==========================================
        // 2. RECHTER HAUPTBEREICH
        // ==========================================
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // A) Source Panel oben
            SourcePanel {
                id: pnlSourceInstance
                Layout.fillWidth: true

                onReloadRequested: (strPath) => {
                                       console.log("[Action] Lade DVD-Pfad: " + strPath)
                                       backend.dvdReader.openAndParseDvd(strPath)
                                       backend.parseDvdMetadata(strPath)
                                   }

                onEjectRequested: (path) => {
                                      console.log("[Action] Eject angefordert für Pfad: " + path)
                                      driveManager.ejectDisk(path)
                                  }
            }

            // B) Worker Panel (Tabs / Stream-Ansicht) in der Mitte
            WorkerPanel {
                id: pnlWorkerInstance
            }

            // C) Progress Panel
            ProgressPanel {
                id: pnlProgressInstance
                Layout.fillWidth: true
                isRipping: ripManager.isRipping
            }

            // D) Target Panel unten
            TargetPanel {
                id: pnlTargetInstance
            }

            // E) Einklappbarer Konsolen- und Kommando-Bereich
            ConsolePanel {
                id: pnlConsoleInstance
            }
        }
    }

    // ==========================================
    // 3. DIALOGE / OVERLAYS
    // ==========================================
    AppMessageDialog {
        id: appMessageDialog

        onConfirmed: {
            backend.confirmModeChange(true);
        }
        onCancelled: {
            backend.confirmModeChange(false);
        }
    }

    RipProgressDialog {
        id: ripDialog
    }
}