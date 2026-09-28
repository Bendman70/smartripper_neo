import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import "../themes"

ColumnLayout {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    spacing: 0

    property alias currentIndex: stackLayout.currentIndex
    property var tabTitles: []

    default property alias content: stackLayout.data

    readonly property real tabWidth: 140
    readonly property real tabSpacing: 4
    readonly property real headerHeight: 30
    readonly property real contentMargin: 6

    // --- TAB HEADER ---
    Row {
        Layout.fillWidth: true
        Layout.preferredHeight: root.headerHeight
        spacing: root.tabSpacing

        Repeater {
            model: root.tabTitles.length > 0 ? root.tabTitles : []

            delegate: Item {
                id: tabItem
                width: root.tabWidth
                height: root.headerHeight

                property bool isActive: stackLayout.currentIndex === index

                Shape {
                    anchors.fill: parent

                    ShapePath {
                        fillColor: tabItem.isActive ? "#05070a" : "#0f1420"
                        strokeColor: tabItem.isActive ? colNeonCyan : "#2f4268"
                        strokeWidth: 1
                        startX: 0.5; startY: height

                        PathLine { x: 0.5; y: uiRadius }
                        PathArc {
                            x: uiRadius; y: 0.5
                            radiusX: uiRadius; radiusY: uiRadius
                            useLargeArc: false
                            direction: PathArc.Clockwise
                        }
                        PathLine { x: tabItem.width - uiRadius; y: 0.5 }
                        PathArc {
                            x: tabItem.width - 0.5; y: uiRadius
                            radiusX: uiRadius; radiusY: uiRadius
                            useLargeArc: false
                            direction: PathArc.Clockwise
                        }
                        PathLine { x: tabItem.width - 0.5; y: height }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    text: modelData
                    color: tabItem.isActive ? colNeonCyan : colTextLight
                    font.bold: true
                    font.pixelSize: 11
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: stackLayout.currentIndex = index
                }
            }
        }
    }

    // --- HAUPT-CONTAINER ---
    Shape {
        id: mainShape
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.bottomMargin: 6
        z: 1

        // 1. Füllung mit allen vier Ecken nach außen abgerundet
        ShapePath {
            fillColor: "#05070a"
            strokeColor: "transparent"
            startX: 0.5; startY: 0.5

            PathLine { x: mainShape.width - 0.5 - uiRadius; y: 0.5 }
            PathArc { x: mainShape.width - 0.5; y: 0.5 + uiRadius; radiusX: uiRadius; radiusY: uiRadius; useLargeArc: false; direction: PathArc.Clockwise }
            PathLine { x: mainShape.width - 0.5; y: mainShape.height - 1.0 - uiRadius }
            PathArc { x: mainShape.width - 0.5 - uiRadius; y: mainShape.height - 1.0; radiusX: uiRadius; radiusY: uiRadius; useLargeArc: false; direction: PathArc.Clockwise }
            PathLine { x: 0.5 + uiRadius; y: mainShape.height - 1.0 }
            PathArc { x: 0.5; y: mainShape.height - 1.0 - uiRadius; radiusX: uiRadius; radiusY: uiRadius; useLargeArc: false; direction: PathArc.Clockwise }
            PathLine { x: 0.5; y: 0.5 }
        }

        // 2. Äußerer Rahmen: Linker oberer Abschnitt (bis zum aktiven Tab)
        ShapePath {
            fillColor: "transparent"
            strokeColor: currentIndex > 0 ? colNeonCyan : "transparent"
            strokeWidth: 1
            startX: 0.5; startY: 0.5
            PathLine { x: currentIndex * (root.tabWidth + root.tabSpacing); y: 0.5 }
        }

        // 3. Äußerer Rahmen: Rechter oberer Abschnitt (vom Tab bis zur oberen rechten Ecke inkl. Radius)
        ShapePath {
            fillColor: "transparent"
            strokeColor: colNeonCyan
            strokeWidth: 1
            startX: (currentIndex * (root.tabWidth + root.tabSpacing)) + root.tabWidth; startY: 0.5
            PathLine { x: mainShape.width - 0.5 - uiRadius; y: 0.5 }
            PathArc {
                x: mainShape.width - 0.5; y: 0.5 + uiRadius
                radiusX: uiRadius; radiusY: uiRadius
                useLargeArc: false
                direction: PathArc.Clockwise
            }
        }

        // 4. Äußerer Rahmen: Rechte Seite, Unterseite und linke Seite (mit allen Ecken)
        ShapePath {
            fillColor: "transparent"
            strokeColor: colNeonCyan
            strokeWidth: 1
            startX: mainShape.width - 0.5; startY: 0.5 + uiRadius
            PathLine { x: mainShape.width - 0.5; y: mainShape.height - 1.0 - uiRadius }
            PathArc { x: mainShape.width - 0.5 - uiRadius; y: mainShape.height - 1.0; radiusX: uiRadius; radiusY: uiRadius; useLargeArc: false; direction: PathArc.Clockwise }
            PathLine { x: 0.5 + uiRadius; y: mainShape.height - 1.0 }
            PathArc { x: 0.5; y: mainShape.height - 1.0 - uiRadius; radiusX: uiRadius; radiusY: uiRadius; useLargeArc: false; direction: PathArc.Clockwise }
            PathLine { x: 0.5; y: 0.5 }
        }

        StackLayout {
            id: stackLayout
            anchors.fill: parent
            anchors.margins: root.contentMargin
            currentIndex: 0
        }
    }
}