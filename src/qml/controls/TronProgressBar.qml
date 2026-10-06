import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Particles 2.15

Item {
    id: tronProgressBar
    width: 300
    height: 24

    property real value: 0.0 // Property hinzugefügt

    Rectangle {
        anchors.fill: parent
        color: "#111116"
        radius: 2
        border.color: "#2f4268"
        border.width: 1
    }

    Item {
        id: sparkler
        anchors.fill: parent
        anchors.margins: 4

        // 1. Der Metallstab / Hintergrund des Balkens
        Rectangle {
            id: barBackground
            anchors.fill: parent
            color: "#1b2436"
            radius: 2
        }

        // 2. Der eigentliche Fortschrittsbalken (skaliert nach value)
        Rectangle {
            id: burnableMaterial
            height: parent.height
            width: parent.width * Math.max(0.0, Math.min(1.0, tronProgressBar.value))
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            color: colNeonCyan
            radius: 2

            Behavior on width { NumberAnimation { duration: 50 } }
        }
    }

    ParticleSystem { id: particleSystem }

    Emitter {
        id: emitter
        system: particleSystem
        enabled: tronProgressBar.value > 0 && tronProgressBar.value < 1.0
        x: burnableMaterial.width
        y: height / 2

        emitRate: 40
        lifeSpan: 300
        size: 3
        sizeVariation: 2

        velocity: AngleDirection {
            angle: 0
            angleVariation: 360
            magnitude: 60
            magnitudeVariation: 20
        }
    }

    ImageParticle {
        system: particleSystem
        source: "qrc:///particleresources/glowdot.png"
        color: "#FFAA00"
        colorVariation: 0.3
        alpha: 0.8
    }
}