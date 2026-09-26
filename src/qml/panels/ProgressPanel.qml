import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: pnlProgress

    // Property, die von außen (Main.qml) gesteuert wird
    property bool isRipping: false

    // Sichtbar nur während des Rips; Höhe wird bei Inaktivität auf 0 gesetzt (keine Lücke im Layout)
    visible: isRipping
    Layout.fillWidth: true
    Layout.preferredHeight: visible ? 70 : 0
    radius: uiRadius

    // Verhalten beim Ein- und Ausblenden sanft gestalten (optional)
    Behavior on Layout.preferredHeight {
        NumberAnimation { duration: 200 }
    }

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    // Äußerer Cyberpunk-Rahmen
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 6

        // OBERE ZEILE: Infos (Bytes / Gesamt & Geschwindigkeit)
        RowLayout {
            Layout.fillWidth: true
            spacing: 15

            Text {
                id: lblBytesInfo
                text: "Transferred: 0 MB / 0 MB" // Später an ripManager binden
                color: colTextLight
                font.family: "Monospace"
                font.pixelSize: 11
                Layout.fillWidth: true
            }

            Text {
                id: lblSpeed
                text: "Speed: 0 KB/s" // Später an ripManager binden
                color: colNeonCyan
                font.family: "Monospace"
                font.pixelSize: 11
                horizontalAlignment: Text.AlignRight
            }
        }

        // UNTERE ZEILE: Fortschrittsbalken + Prozentwert
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Text {
                text: "PROGRESS:"
                color: colNeonCyan
                font.pixelSize: 12
                font.bold: true
            }

            ProgressBar {
                id: progressBar
                Layout.fillWidth: true
                Layout.preferredHeight: 12
                from: 0
                to: 100
                value: 0 // Später an ripManager.progressPercent binden

                background: Rectangle {
                    color: "#05070a"
                    border.color: colNeonBlue
                    border.width: 1
                    radius: uiRadius
                }

                contentItem: Item {
                    scale: progressBar.visualPosition
                    transformOrigin: Item.Left
                    Rectangle {
                        width: progressBar.width
                        height: progressBar.height
                        color: colNeonCyan
                        radius: uiRadius
                    }
                }
            }

            Text {
                id: lblPercent
                text: Math.round(progressBar.value) + "%"
                color: colTextLight
                font.family: "Monospace"
                font.pixelSize: 12
                Layout.preferredWidth: 45
                horizontalAlignment: Text.AlignRight
            }
        }
    }
}