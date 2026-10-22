import QtQuick 2.15
import QtQuick.Controls 2.15
import "../themes"

Item {
    id: tronProgressBar
    width: 300
    // Die Gesamthöhe passt sich dynamisch an die gewünschte Balkendicke + etwas Puffer an
    height: barHeight + 8

    property real value: 0.0      // Wert von 0.0 bis 1.0
    property real barHeight: 3.0  // Einstellbare Dicke des eigentlichen Balkens (Standard: 3px)

    // Äußerer Hintergrund und Rahmen
    Rectangle {
        anchors.fill: parent
        color: "#0c121d"
        radius: height / 2
        border.color: "#2f4268"
        border.width: 1

        // Der eigentliche Fortschrittsbalken mit variabler Dicke
        Rectangle {
            id: fillBar
            height: tronProgressBar.barHeight
            width: (parent.width - 4) * Math.max(0.0, Math.min(1.0, tronProgressBar.value))
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 2
            color: colNeonCyan
            radius: tronProgressBar.barHeight / 2

            // Sanfte Animation bei Wertänderungen
            Behavior on width { NumberAnimation { duration: 100 } }
        }
    }
}