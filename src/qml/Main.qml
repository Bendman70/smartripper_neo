import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "panels"   // Importiert den Ordner direkt
import "themes"   // Importiert den Themes-Ordner direkt

Window {
    id: mainWindow
    width: 1024
    height: 768
    visible: true
    title: "Smartripper Neo"

    readonly property color colBackground: "#07090e"
    readonly property color colNeonCyan: "#00f0ff"
    readonly property color colNeonBlue: "#0077ff"
    readonly property color colTextLight: "#e0e6ed"
    readonly property color colTextDark: "#07090e"
    readonly property int uiBorderWidth: 1
    readonly property int uiRadius: 4

    color: colBackground

    // Verbindung für Konsolenausgaben vom C++ Backend zum ConsolePanel
    Connections {
        target: dvdReaderBackend

        function onAppendToConsole(message) {
            pnlConsoleInstance.appendLog(message)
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

            // Validierung, ob alle Voraussetzungen für den Rip erfüllt sind
            //hasValidSource: pnlSourceInstance.hasValidSource // (Falls im SourcePanel vorhanden, alternativ an Pfad binden)
            //hasValidTarget: pnlTargetInstance.hasValidTarget // (Falls im TargetPanel vorhanden, alternativ an Pfad binden)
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

                // Wird ausgelöst, wenn der Nutzer auf "Reload" / "Scan" klickt
                onReloadRequested: (strPath) => {
                                       console.log("[Action] Lade DVD-Pfad: " + strPath)
                                       dvdReaderBackend.openAndParseDvd(strPath)
                                       dvdReaderBackend.parseDvdMetadata(strPath)
                                   }

                // Wird ausgelöst, wenn der Nutzer auf "Eject" klickt
                onEjectRequested: (path) => {
                                      console.log("[Action] Eject angefordert für Pfad: " + path)
                                      driveManager.ejectDisk(path)
                                  }
            }

            // B) Worker Panel (Tabs / Stream-Ansicht) in der Mitte
            WorkerPanel {
                id: pnlWorkerInstance
            }

            // C) Progress Panel (NEU: Zwischen Worker und Target platziert)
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
}