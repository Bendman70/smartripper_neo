import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../themes"

Popup {
    id: editPopup
    width: 400
    height: 100
    modal: true
    focus: true

    property string fieldName: ""
    property string initialText: ""

    // Positioniert sich direkt an den übergebenen Koordinaten
    function openAt(posX, posY, containerWidth, containerHeight) {
        var targetX = (containerWidth - width) / 2; // Horizontal zentriert im Container
        var targetY = posY;

        // Falls nach unten kein Platz ist, nach oben verschieben
        if (targetY + height > containerHeight) {
            targetY = posY - height - 4;
        }

        x = Math.max(10, targetX);
        y = Math.max(10, targetY);
        open();
    }

    signal saved(string newText)

    onOpened: {
        textArea.text = initialText;
        textArea.forceActiveFocus();
        textArea.cursorPosition = textArea.text.length;
    }

    background: Rectangle {
        color: "#0c121d"
        border.color: "#cc5500"
        border.width: 1
        radius: 4
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            Text {
                text: qsTr("Bearbeiten: ") + editPopup.fieldName
                color: colNeonCyan
                font.pixelSize: 11
                font.bold: true
                Layout.fillWidth: true
            }

            RowLayout {
                spacing: 4

                Button {
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    contentItem: Text {
                        text: "✔"
                        font.pixelSize: 10
                        color: colNeonCyan
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: parent.hovered ? "#143d2c" : "#0c1e16"
                        border.color: "#00ffcc"
                        border.width: 1
                        radius: 2
                    }
                    onClicked: {
                        editPopup.saved(textArea.text);
                        editPopup.close();
                    }
                }

                Button {
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    contentItem: Text {
                        text: "✕"
                        font.pixelSize: 10
                        color: colNeonCyan
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: parent.hovered ? "#3d1414" : "#1e0c0c"
                        border.color: "#ff4444"
                        border.width: 1
                        radius: 2
                    }
                    onClicked: editPopup.close()
                }
            }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            TextArea {
                id: textArea
                color: "#ffffff"
                selectionColor: "#1e3a5f"
                selectedTextColor: "#ffffff"
                font.pixelSize: 11
                wrapMode: TextArea.WordWrap
                selectByMouse: true
                background: Rectangle {
                    color: "#111622"
                    border.color: "#2f4268"
                    border.width: 1
                    radius: 2
                }

                Keys.onReturnPressed: (event) => {
                    if (event.modifiers & Qt.ControlModifier) {
                        editPopup.saved(textArea.text);
                        editPopup.close();
                        event.accepted = true;
                    }
                }
                Keys.onEscapePressed: {
                    editPopup.close();
                }
            }
        }
    }
}