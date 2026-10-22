import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    implicitWidth: 140
    implicitHeight: 32

    signal loadClicked()
    signal saveClicked()

    property bool selected: false

    readonly property bool hoverLeft: leftMouseArea.containsMouse
    readonly property bool hoverRight: rightMouseArea.containsMouse
    readonly property bool anyHover: hoverLeft || hoverRight
    readonly property bool pressedLeft: leftMouseArea.pressed
    readonly property bool pressedRight: rightMouseArea.pressed
    readonly property bool anyPressed: pressedLeft || pressedRight

    // --- KLASSISCHER, SAUBERER TRON-HINTERGRUND MIT 3D-VERLAUF ---
    Rectangle {
        id: bgRect
        anchors.fill: parent
        radius: 4

        // 3D-Verlauf für haptische Tiefe
        gradient: Gradient {
            GradientStop { position: 0.0; color: root.selected ? "#183d47" : (root.anyPressed ? "#060b10" : (root.anyHover ? "#1e3342" : "#131c2e")) }
            GradientStop { position: 0.5; color: root.selected ? "#102a30" : (root.anyPressed ? "#0a131a" : (root.anyHover ? "#16222a" : "#0b0f19")) }
            GradientStop { position: 1.0; color: root.selected ? "#081519" : (root.anyPressed ? "#04070a" : (root.anyHover ? "#0e151d" : "#06080e")) }
        }

        // Präziser, scharfer Neon-Rahmen
        border.color: root.selected ? "#00ffcc" : (root.anyHover ? "#00ffcc" : "#2f4268")
        border.width: root.selected ? 2 : 1

        Behavior on border.color { ColorAnimation { duration: 150 } }

        // Erhabener 3D-Lichtreflex oben
        Rectangle {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1
            height: 1
            color: "#ffffff"
            opacity: root.anyPressed ? 0.05 : 0.2
        }

        // Innerer Schatten unten
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 1
            height: 1
            color: "#000000"
            opacity: 0.5
        }
    }

    // --- INHALT ---
    Item {
        anchors.fill: parent
        clip: true

        // 1. ZUSTAND: Standard-Text "Load / Save"
        RowLayout {
            anchors.centerIn: parent
            spacing: 6

            transform: Translate {
                y: root.anyHover ? -25 : 0
                Behavior on y { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            }
            opacity: root.anyHover ? 0 : 1
            Behavior on opacity { NumberAnimation { duration: 120 } }

            Text {
                text: "Load"
                color: "#c5c6c7"
                font.pixelSize: 11
                font.bold: true
                font.family: "Monospace"
            }
            Text {
                text: "/"
                color: "#2f4268"
                font.pixelSize: 11
                font.bold: true
            }
            Text {
                text: "Save"
                color: "#c5c6c7"
                font.pixelSize: 11
                font.bold: true
                font.family: "Monospace"
            }
        }

        // 2. ZUSTAND: Hover Links (Load Session)
        Text {
            text: "Load Session"
            color: "#00ffcc"
            font.pixelSize: 11
            font.bold: true
            font.family: "Monospace"
            anchors.centerIn: parent

            transform: Translate {
                y: root.hoverLeft ? 0 : 25
                Behavior on y { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            }
            opacity: root.hoverLeft ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 120 } }
        }

        // 3. ZUSTAND: Hover Rechts (Save Session)
        Text {
            text: "Save Session"
            color: "#00ffcc"
            font.pixelSize: 11
            font.bold: true
            font.family: "Monospace"
            anchors.centerIn: parent

            transform: Translate {
                y: root.hoverRight ? 0 : 25
                Behavior on y { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            }
            opacity: root.hoverRight ? 1 : 0
            Behavior on opacity { NumberAnimation { duration: 120 } }
        }
    }

    // --- INTERAKTION ---
    Row {
        anchors.fill: parent
        MouseArea {
            id: leftMouseArea
            width: parent.width / 2
            height: parent.height
            hoverEnabled: true
            onClicked: root.loadClicked()
        }
        MouseArea {
            id: rightMouseArea
            width: parent.width / 2
            height: parent.height
            hoverEnabled: true
            onClicked: root.saveClicked()
        }
    }
}