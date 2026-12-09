import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "panels"
import "themes"
import "dialogs"
import "controls"

/**
 * @file Main.qml
 * @brief Hauptfenster und zentrales Layout der Applikation.
 *
 * Diese Datei definiert das Grundgerüst der Benutzeroberfläche. Sie instanziiert
 * die verschiedenen Teil-Panels (Buttonbar, Source, Worker, Progress, Target, Console)
 * und verbindet globale Backend-Signale (z. B. für Dialoge und Konsolenausgaben) mit der UI.
 */
ApplicationWindow {
    id: mainWindow
    width: 1024
    height: 768
    visible: true
    title: qsTr("Smartripper Neo")

    // Rahmenloses Fenster aktivieren, damit die eigene Titelleiste greift
    flags: Qt.Window | Qt.FramelessWindowHint | Qt.CustomizeWindowHint

    // Globale Farb- und Design-Definitionen (Tron-Theme)
    readonly property color colBackground: "#0f0718"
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

    // ============================================================
    // GLOBALE C++ BACKEND VERBINDUNGEN (Facade)
    // ============================================================
    Connections {
        target: backend

        // Leitet Log-Nachrichten an das ConsolePanel weiter
        function onAppendToConsole(message) {
            pnlConsoleInstance.appendLog(message)
        }

        // Steuert das Aufpoppen von globalen Warn- und Informationsdialogen
        function onShowAppDialog(title, message, level, showCancel) {
            appMessageDialog.dialogTitle = title;
            appMessageDialog.message = message;
            appMessageDialog.warningLevel = level;
            appMessageDialog.showCancelButton = showCancel;
            appMessageDialog.open();
        }

        // --- HIER NEU: Setzt den Titel direkt im SourcePanel, sobald das Backend ihn vorschlägt ---
        function onSuggestTitle(title) {
            if (pnlSourceInstance) {
                pnlSourceInstance.seriesTitle = title;
            }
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

            isRipping: (backend && backend.derWaechterImWasser && backend.derWaechterImWasser.activeRipManagers.length > 0)

            onStartRequested: {
                console.log("[Action] Starte parallelen Ripping-Vorgang...")
                // Holt den Projektnamen direkt aus dem SourcePanel
                var projectName = (pnlSourceInstance && pnlSourceInstance.seriesTitle) ? pnlSourceInstance.seriesTitle : "Unbenanntes_Medium"
                var targetPath = (pnlTargetInstance && pnlTargetInstance.targetText) ? pnlTargetInstance.targetText : ""
                if (backend && backend.startRip(projectName, targetPath)) {
                    ripDialog.open()
                }
            }
            onCancelRequested: {
                console.log("[Action] Vorgang abgebrochen.")
                if (backend && backend.derWaechterImWasser && backend.derWaechterImWasser.activeRipManagers) {
                    var managers = backend.derWaechterImWasser.activeRipManagers;
                    for (var i = 0; i < managers.length; ++i) {
                        managers[i].cancelRip();
                    }
                }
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
            }

            // B) Worker Panel (Tabs / Stream-Ansicht) in der Mitte
            WorkerPanel {
                id: pnlWorkerInstance
            }

            // C) Progress Panel
            ProgressPanel {
                id: pnlProgressInstance
                Layout.fillWidth: true
                isRipping: (backend && backend.derWaechterImWasser && backend.derWaechterImWasser.activeRipManagers.length > 0)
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
    // 3. DIALOGE / OVERLAYS & KLICK-SCHILD
    // ==========================================
    AppMessageDialog {
        id: appMessageDialog

        onConfirmed: {
            if (backend && backend.handleDialogResponse) {
                backend.handleDialogResponse(true);
            }
        }
        onCancelled: {
            if (backend && backend.handleDialogResponse) {
                backend.handleDialogResponse(false);
            }
        }
    }

    RipProgressDialog {
        id: ripDialog
    }

    // Modernes, zentrales Klick-Schild für alle offenen Dialoge
    Rectangle {
        anchors.fill: parent
        color: "transparent"
        // Schaltet sich ein, sobald entweder die Messagebox oder ein anderer Dialog sichtbar ist
        visible: appMessageDialog.visible // Falls du weitere Dialog-IDs hast, hier mit "||" verknüpfen
        z: 999

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons

            onPressed: (mouse) => {
                           // Erlaubt das Greifen der Haupt-Titelzeile ganz oben (Y <= 40) zum Verschieben,
                           // blockiert aber jede Interaktion im Rest des Fensters, solange der Dialog offen ist.
                           if (mouse.y <= 40) {
                               mouse.accepted = false;
                           } else {
                               mouse.accepted = true;
                           }
                       }
            onPositionChanged: (mouse) => {
                                   if (mouse.y <= 40) mouse.accepted = false;
                                   else mouse.accepted = true;
                               }
            onReleased: (mouse) => {
                            if (mouse.y <= 40) mouse.accepted = false;
                            else mouse.accepted = true;
                        }
            onClicked: (mouse) => {
                           if (mouse.y <= 40) mouse.accepted = false;
                           else mouse.accepted = true;
                       }
            onDoubleClicked: (mouse) => {
                                 // Verhindert z.B. Maximieren via Doppelklick auf die Titelseite bei offenem Dialog
                                 if (mouse.y <= 40) {
                                     mouse.accepted = true;
                                 }
                             }
        }
    }
}