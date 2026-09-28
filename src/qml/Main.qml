import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "panels"   // Importiert den Ordner direkt
import "themes"   // Importiert den Themes-Ordner direkt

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
    header: Rectangle {
        id: customTitleBar
        width: parent.width
        height: 36
        color: mainWindow.colBackground

        // Dezent getrennter unterer Rand in Neon-Cyan
        Rectangle {
            width: parent.width
            height: 1
            anchors.bottom: parent.bottom
            color: mainWindow.colNeonCyan
            opacity: 0.2
        }

        // 1. MouseArea ZUERST definieren, damit sie im Hintergrund liegt
        MouseArea {
            anchors.fill: parent
            property point clickPos: "0,0"
            onPressed: (mouse) => {
                           clickPos = Qt.point(mouse.x, mouse.y)
                       }
            onPositionChanged: (mouse) => {
                                   var delta = Qt.point(mouse.x - clickPos.x, mouse.y - clickPos.y)
                                   mainWindow.x += delta.x
                                   mainWindow.y += delta.y
                               }
        }

        // 2. RowLayout DANACH definieren, damit die Buttons OBEN LIEGEN und klickbar sind
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 4
            spacing: 8

            // Fenstertitel in colNeonCyan
            Text {
                text: mainWindow.title
                color: mainWindow.colNeonCyan
                font.bold: true
                font.pixelSize: 13
                Layout.fillWidth: true
            }

            // Minimieren-Button
            Button {
                text: "🗕"
                implicitWidth: 32
                implicitHeight: 28
                contentItem: Text {
                    text: parent.text
                    color: mainWindow.colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: parent.hovered ? "#2200f0ff" : "transparent"
                }
                onClicked: windowController.minimize(mainWindow)
            }

            // Maximieren / Wiederherstellen-Button
            Button {
                text: windowController.isMaximized(mainWindow) ? "🗗" : "🗖"
                implicitWidth: 32
                implicitHeight: 28
                contentItem: Text {
                    text: parent.text
                    color: mainWindow.colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: parent.hovered ? "#2200f0ff" : "transparent"
                }
                onClicked: windowController.toggleMaximize(mainWindow)
            }

            // Schließen-Button
            Button {
                text: "✕"
                implicitWidth: 32
                implicitHeight: 28
                contentItem: Text {
                    text: parent.text
                    color: mainWindow.colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    color: parent.hovered ? "#ccff0000" : "transparent"
                }
                onClicked: windowController.closeApp()
            }
        }
    }

    // Verbindung für Konsolenausgaben vom C++ Backend zum ConsolePanel
    Connections {
        target: backend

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
                                       backend.openAndParseDvd(strPath)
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
}