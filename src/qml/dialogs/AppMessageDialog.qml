import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: appMessageDialog
    width: 440
    modal: true
    focus: true
    padding: 20

    // Nur per Escape oder über die Buttons schliessen (kein Schliessen durch Klick außerhalb)
    closePolicy: Popup.CloseOnEscape

    // Horizontale Zentrierung, y definiert die Endposition unter der Titlebar (50px)
    x: parent ? (parent.width - width) / 2 : 0
    y: 50

    // --- Fließende Enter- und Exit-Animationen für das Auf- und Abgleiten ---
    enter: Transition {
        NumberAnimation {
            property: "y"
            from: -height - 50
            to: 50
            duration: 250
            easing.type: Easing.OutCubic
        }
        NumberAnimation {
            property: "opacity"
            from: 0.0
            to: 1.0
            duration: 200
        }
    }

    exit: Transition {
        NumberAnimation {
            property: "y"
            from: 50
            to: -height - 50
            duration: 200
            easing.type: Easing.InCubic
        }
        NumberAnimation {
            property: "opacity"
            from: 1.0
            to: 0.0
            duration: 150
        }
    }

    // --- Konfigurierbare Eigenschaften ---
    property string dialogTitle: "Hinweis"
    property string message: ""

    // Warnlevel: 0 = Info, 1 = Warning, 2 = Error, 3 = Success
    property int warningLevel: 0

    // Button-Konfiguration
    property bool showConfirmButton: true
    property string confirmText: "OK"
    property bool showCancelButton: false
    property string cancelText: "Abbrechen"

    signal confirmed()
    signal cancelled()

    background: Rectangle {
        color: "#181a20"
        border.color: appMessageDialog.accentColor
        border.width: 1
        radius: 8
    }

    // Automatische Bestimmung von Farben und Symbolen je nach Level (Tron-Design)
    readonly property color accentColor: {
        switch (warningLevel) {
            case 1: return "#f39c12"; // Warning (Orange/Gelb)
            case 2: return "#e74c3c"; // Error (Neon-Rot)
            case 3: return "#2ecc71"; // Success (Grün)
            default: return "#00d2ff"; // Info (Cyan / Tron-Blau)
        }
    }

    readonly property string levelSymbol: {
        switch (warningLevel) {
            case 1: return "⚠";
            case 2: return "✕";
            case 3: return "✓";
            default: return "ℹ";
        }
    }

    contentItem: ColumnLayout {
        spacing: 16

        // Kopfbereich mit Symbol und Titel
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Rectangle {
                width: 36; height: 36
                radius: 18
                color: Qt.alpha(appMessageDialog.accentColor, 0.15)
                border.color: appMessageDialog.accentColor
                border.width: 1

                Text {
                    anchors.centerIn: parent
                    text: appMessageDialog.levelSymbol
                    color: appMessageDialog.accentColor
                    font.pixelSize: 18
                    font.bold: true
                }
            }

            Text {
                Layout.fillWidth: true
                text: appMessageDialog.dialogTitle
                color: "#ffffff"
                font.pixelSize: 18
                font.bold: true
            }
        }

        // Trennlinie mit Neon-Schimmer
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: Qt.alpha(appMessageDialog.accentColor, 0.3)
        }

        // Nachrichtentext
        Text {
            Layout.fillWidth: true
            text: appMessageDialog.message
            color: "#dcdde1"
            font.pixelSize: 14
            wrapMode: Text.WordWrap
        }

        // Button-Leiste (Abbrechen-Button konsequent ganz rechts)
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 8
            spacing: 12

            Item { Layout.fillWidth: true } // Spacer

            Button {
                visible: appMessageDialog.showConfirmButton
                text: appMessageDialog.confirmText
                onClicked: {
                    appMessageDialog.confirmed();
                    appMessageDialog.close();
                }
                background: Rectangle {
                    color: appMessageDialog.accentColor
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: "#1e1e2f"
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                visible: appMessageDialog.showCancelButton
                text: appMessageDialog.cancelText
                onClicked: {
                    appMessageDialog.cancelled();
                    appMessageDialog.close();
                }
                background: Rectangle {
                    color: "transparent"
                    border.color: "#57606f"
                    border.width: 1
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: "#a4b0be"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}