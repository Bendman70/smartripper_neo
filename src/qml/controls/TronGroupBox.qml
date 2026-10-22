import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: tronGroupBox

    property string categoryTitle: ""
    property bool showFrame: true  // Steuert, ob Kasten & Badge aktiv sind
    property int titlePixelSize: 9  // Schriftgrad des Titels nach außen gegeben
    default property alias contentData: innerColumn.data

    // Klassischer Tron-Look: Dunkler, transparenter Hintergrund mit Neon-Cyan Rahmen
    color: showFrame ? "#101622" : "transparent"
    border.color: showFrame ? "#00adb5" : "transparent"
    border.width: showFrame ? 1 : 0
    radius: 4

    // Als Mindesthöhe dienen, aber nach oben hin flexibel für Layout.fillHeight bleiben
    implicitHeight: showFrame ? Math.max(innerColumn.implicitHeight + 20, 60) : innerColumn.implicitHeight

    // Kategorie-Badge oben auf dem Rahmen (nur im Rahmen-Modus sichtbar)
    Rectangle {
        y: -10
        x: 12
        height: 16
        width: catLabelText.implicitWidth + 12
        color: "#101622"
        border.color: "#00adb5"
        border.width: 1
        radius: 2
        z: 5
        visible: tronGroupBox.showFrame

        Text {
            id: catLabelText
            anchors.centerIn: parent
            text: tronGroupBox.categoryTitle
            color: "#00f0ff" // Leuchtendes Neon-Cyan für den Titel
            font.pixelSize: tronGroupBox.titlePixelSize
            font.bold: true
        }
    }

    // Korrigiertes Layout: Füllt den Container und reicht die Höhe an Kinder weiter
    ColumnLayout {
        id: innerColumn
        anchors.fill: parent
        anchors.topMargin: showFrame ? 14 : 0
        anchors.bottomMargin: showFrame ? 8 : 0
        anchors.leftMargin: showFrame ? 8 : 0
        anchors.rightMargin: showFrame ? 8 : 0
        spacing: 6
    }
}