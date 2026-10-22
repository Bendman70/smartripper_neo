import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: control
    Layout.fillWidth: true
    implicitHeight: 24

    // --- Eigenschaften, die sich exakt wie eine ComboBox verhalten ---
    property var model: []
    property int currentIndex: -1
    property string currentText: txtInput.text
    property alias editText: txtInput.text
    property string textRole: ""

    signal activated(int index)
    signal accepted()

    readonly property string colorNormalBorder: "#2f4268"   // Blau
    readonly property string colorActiveBorder: "#00f0ff"   // TronCyan
    readonly property string colorDisabledBorder: "#444444" // Grau
    readonly property string colorCyan: "#00f0ff"
    readonly property string colorGray: "#666666"

    readonly property bool isListEmpty: control.model.length === 0

    // Hauptfeld (Sieht exakt aus wie eine TextBox, hat aber den Pfeil rechts)
    Rectangle {
        anchors.fill: parent
        color: "#0c121d"
        border.color: !control.enabled ? control.colorDisabledBorder
                    : txtInput.activeFocus || popup.visible ? control.colorActiveBorder
                    : control.colorNormalBorder
        border.width: 1
        radius: 3

        TextInput {
            id: txtInput
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 24
            verticalAlignment: TextInput.AlignVCenter
            font.family: "Monospace"
            font.pixelSize: 11
            color: control.enabled ? "#ffffff" : control.colorGray
            enabled: control.enabled
            selectionColor: "#1e3a5f"
            selectedTextColor: control.colorCyan

            onAccepted: {
                control.accepted();
            }
        }

        // Dropdown Pfeil-Button
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: "▼"
            color: (!control.enabled || control.isListEmpty) ? control.colorGray : control.colorCyan
            font.pixelSize: 9

            MouseArea {
                anchors.fill: parent
                anchors.margins: -4
                enabled: control.enabled && !control.isListEmpty
                onClicked: {
                    if (popup.visible) {
                        popup.close();
                    } else {
                        popup.open();
                    }
                }
            }
        }
    }

    // Dropdown Popup
    Popup {
        id: popup
        y: control.height + 2
        width: control.width
        implicitHeight: Math.min(listView.contentHeight + 2, 200)
        padding: 1

        background: Rectangle {
            color: "#0c121d"
            border.color: control.colorNormalBorder
            border.width: 1
            radius: 3
        }

        contentItem: ListView {
            id: listView
            clip: true
            model: control.model
            implicitHeight: contentHeight

            delegate: ItemDelegate {
                id: delItem
                width: popup.width - 2
                height: 28

                contentItem: Text {
                    // Unterstützt sowohl simple Arrays als auch Objekt-Modelle mit textRole
                    text: {
                        if (typeof modelData === "object" && modelData !== null) {
                            return control.textRole !== "" ? modelData[control.textRole] : (modelData.label || modelData.text || "");
                        }
                        return modelData;
                    }
                    color: delItem.highlighted ? "#ffffff" : "#8fa3bf"
                    font.family: "Monospace"
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                }

                background: Rectangle {
                    color: delItem.highlighted ? "#1e3a5f" : "transparent"
                }

                onClicked: {
                    control.currentIndex = index;
                    let val = modelData;
                    if (typeof modelData === "object" && modelData !== null) {
                        val = control.textRole !== "" ? modelData[control.textRole] : (modelData.label || modelData.text || "");
                    }
                    txtInput.text = val;
                    control.activated(index);
                    popup.close();
                }
            }
        }
    }
}