import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

TextField {
    id: control
    Layout.fillWidth: true
    implicitHeight: 24

    // Farbdefinitionen für das einheitliche Tron-Schema
    readonly property string colorNormalBorder: "#2f4268"   // Blau (wie das Standard-Feld)
    readonly property string colorActiveBorder: "#00f0ff"   // TronCyan
    readonly property string colorDisabledBorder: "#444444" // Grau
    readonly property string colorCyan: "#00f0ff"           // TronCyan
    readonly property string colorGray: "#666666"           // Grau

    // Design-Anpassungen für das TextInput-Innerstes
    font.family: "Monospace"
    font.pixelSize: 11
    color: control.enabled ? "#ffffff" : colorGray
    verticalAlignment: TextInput.AlignVCenter
    leftPadding: 8
    rightPadding: 8
    selectionColor: "#1e3a5f"
    selectedTextColor: colorCyan

    // 1., 2. & 3. Rahmenfarbe je nach State (enabled/activeFocus)
    background: Rectangle {
        color: "#0c121d"
        border.color: !control.enabled ? colorDisabledBorder
                    : control.activeFocus ? colorActiveBorder
                    : colorNormalBorder
        border.width: 1
        radius: 3
    }
}