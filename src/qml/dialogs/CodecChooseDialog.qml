import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../controls"

TronDialog {
    id: codecDialog
    width: 450
    height: 350

    titleText: "Codec & Preset Wählen"

    showStandardButtons: true
    showCancelButton: true
    okButtonText: "SPEICHERN"
    cancelButtonText: "ABBRECHEN"

    property string streamType: (backend && backend.activeStreamType) ? backend.activeStreamType : "VIDEO"
    property string currentStreamId: (backend && backend.activeStreamId) ? backend.activeStreamId : ""

    property var availableCodecs: (backend && backend.availableCodecs) ? backend.availableCodecs : []
    property int selectedCodecIndex: 0
    property int selectedPresetIndex: 0
    property string selectedPreset: ""
    property var codecNames: {
        var names = [];
        for (var i = 0; i < availableCodecs.length; i++) {
            names.push(availableCodecs[i]["displayName"] || "");
        }
        return names;
    }

    onStreamTypeChanged: updateCodecs()
    onOpened: updateCodecs()

    function syncSelectedPreset() {
        if (selectedCodecIndex >= 0 && selectedCodecIndex < availableCodecs.length) {
            var presets = availableCodecs[selectedCodecIndex]["presets"];
            if (presets !== undefined && selectedPresetIndex >= 0 && selectedPresetIndex < presets.length) {
                selectedPreset = presets[selectedPresetIndex];
                return;
            }
        }
        selectedPreset = "";
    }

    function updateCodecs() {
        if (backend) {
            backend.prepareCodecOptionsForActiveStream();
        }
        selectedCodecIndex = 0;
        selectedPresetIndex = 0;
        syncSelectedPreset();
    }

    onSelectedCodecIndexChanged: {
        selectedPresetIndex = 0;
        syncSelectedPreset();
    }
    onSelectedPresetIndexChanged: syncSelectedPreset()
    onAvailableCodecsChanged: syncSelectedPreset()

    contentComponent: ColumnLayout {
        width: parent.width
        spacing: 12
        Layout.margins: 16

        Label {
            text: "Stream-Typ: " + streamType + " (ID: " + currentStreamId + ")"
            color: colTextLight
            font.pixelSize: 11
            Layout.fillWidth: true
        }

        // 1. Codec-Auswahl
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Label {
                text: "Codec:"
                color: "white"
                font.pixelSize: 12
                Layout.preferredWidth: 100
            }
            ComboBox {
                id: codecCombo
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                model: codecNames
                currentIndex: codecDialog.selectedCodecIndex
                onActivated: (index) => {
                    codecDialog.selectedCodecIndex = index;
                }

                background: Rectangle {
                    color: "#10141e"
                    border.color: codecCombo.pressed || codecCombo.hovered ? colNeonCyan : "#2f4268"
                    border.width: 1
                    radius: 4
                }

                contentItem: Text {
                    leftPadding: 8
                    rightPadding: codecCombo.indicator.width + 10
                    text: codecCombo.displayText
                    color: "white"
                    font.pixelSize: 12
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                indicator: Text {
                    x: codecCombo.width - width - 10
                    y: (codecCombo.height - height) / 2
                    text: "▼"
                    color: colNeonCyan
                    font.pixelSize: 10
                }

                popup: Popup {
                    y: codecCombo.height + 2
                    width: codecCombo.width
                    implicitHeight: contentItem.implicitHeight > 200 ? 200 : contentItem.implicitHeight
                    padding: 1

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: codecCombo.popup.visible ? codecCombo.delegateModel : null
                        ScrollIndicator.vertical: ScrollIndicator { }
                    }

                    background: Rectangle {
                        color: "#161c2b"
                        border.color: colNeonCyan
                        border.width: 1
                        radius: 4
                    }
                }

                delegate: ItemDelegate {
                    width: codecCombo.width
                    height: 28
                    contentItem: Text {
                        text: modelData
                        color: highlighted ? colNeonCyan : "white"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }
                    background: Rectangle {
                        color: highlighted ? "#2200f0ff" : "transparent"
                    }
                    highlighted: codecCombo.highlightedIndex === index
                }
            }
        }

        // 2. Preset / Qualitäts-Auswahl
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Label {
                text: "Preset / Qualität:"
                color: "white"
                font.pixelSize: 12
                Layout.preferredWidth: 100
            }
            ComboBox {
                id: presetCombo
                Layout.fillWidth: true
                Layout.preferredHeight: 30
                currentIndex: codecDialog.selectedPresetIndex
                model: {
                    if (codecDialog.selectedCodecIndex >= 0 && codecDialog.selectedCodecIndex < availableCodecs.length) {
                        var selectedItem = availableCodecs[codecDialog.selectedCodecIndex];
                        return selectedItem["presets"] !== undefined ? selectedItem["presets"] : [];
                    }
                    return [];
                }
                onActivated: (index) => {
                    codecDialog.selectedPresetIndex = index;
                    codecDialog.selectedPreset = currentText;
                }

                background: Rectangle {
                    color: "#10141e"
                    border.color: presetCombo.pressed || presetCombo.hovered ? colNeonCyan : "#2f4268"
                    border.width: 1
                    radius: 4
                }

                contentItem: Text {
                    leftPadding: 8
                    rightPadding: presetCombo.indicator.width + 10
                    text: presetCombo.displayText
                    color: "white"
                    font.pixelSize: 12
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                indicator: Text {
                    x: presetCombo.width - width - 10
                    y: (presetCombo.height - height) / 2
                    text: "▼"
                    color: colNeonCyan
                    font.pixelSize: 10
                }

                popup: Popup {
                    y: presetCombo.height + 2
                    width: presetCombo.width
                    implicitHeight: contentItem.implicitHeight > 200 ? 200 : contentItem.implicitHeight
                    padding: 1

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: presetCombo.popup.visible ? presetCombo.delegateModel : null
                        ScrollIndicator.vertical: ScrollIndicator { }
                    }

                    background: Rectangle {
                        color: "#161c2b"
                        border.color: colNeonCyan
                        border.width: 1
                        radius: 4
                    }
                }

                delegate: ItemDelegate {
                    width: presetCombo.width
                    height: 28
                    contentItem: Text {
                        text: modelData
                        color: highlighted ? colNeonCyan : "white"
                        font.pixelSize: 12
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }
                    background: Rectangle {
                        color: highlighted ? "#2200f0ff" : "transparent"
                    }
                    highlighted: presetCombo.highlightedIndex === index
                }
            }
        }
    }

    onOkClicked: {
        var selectedCodecId = "";
        if (selectedCodecIndex >= 0 && selectedCodecIndex < availableCodecs.length) {
            selectedCodecId = availableCodecs[selectedCodecIndex]["id"];
        }

        if (backend) {
            backend.saveCodecConfiguration(currentStreamId, selectedCodecId, selectedPreset);
        }
        codecDialog.close();
    }

    onCancelClicked: {
        codecDialog.close();
    }
}