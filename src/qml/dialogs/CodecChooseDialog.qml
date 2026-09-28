import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: codecDialog
    title: "Codec & Preset wählen"
    standardButtons: Dialog.Save | Dialog.Cancel
    modal: true
    anchors.centerIn: Overlay.overlay
    width: 450
    height: 350

    // Properties, die von außen gesetzt werden können
    property string streamType: "VIDEO" // "VIDEO" oder "AUDIO"
    property string currentStreamId: ""
    property var codecManager: null // Optional, da CodecManager statisch aufgerufen werden kann

    // Signal, damit das Backend/QML weiß, dass gespeichert wurde
    signal codecSelected(string codecId, string preset)

    // Wir laden die Codec-Optionen direkt aus C++ (CodecManager)
    property var availableCodecs: []

    onOpened: {
        // Holt die passenden Codecs aus dem C++ CodecManager
        availableCodecs = CodecManager.getAvailableCodecs(streamType);

        // Versuche das aktuelle Profil zu laden und passende Auswahl zu treffen
        var profile = CodecManager.loadProfileFromSettings();
        // Hier könntest du bei Bedarf vorauswählen, falls im Profil gespeichert
    }

    onAccepted: {
        var selectedCodec = codecCombo.currentValue;
        var selectedPreset = presetCombo.currentValue;

        // In den Einstellungen / Profil speichern
        var profile = CodecManager.loadProfileFromSettings();
        if (!profile.streams) profile.streams = {};
        profile.streams[currentStreamId] = {
            "codec": selectedCodec,
            "preset": selectedPreset
        };
        CodecManager.saveProfileToSettings(profile);

        emit: codecSelected(selectedCodec, selectedPreset);
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 15

        Label {
            text: "Stream-Typ: " + streamType + " (ID: " + currentStreamId + ")"
            font.bold: true
        }

        // 1. Codec-Auswahl
        RowLayout {
            Layout.fillWidth: true
            Label { text: "Codec:"; width: 100 }
            ComboBox {
                id: codecCombo
                Layout.fillWidth: true
                model: availableCodecs
                textRole: "displayName"
                valueRole: "id"
            }
        }

        // 2. Preset / Qualitäts-Auswahl (dynamisch abhängig vom gewählten Codec)
        RowLayout {
            Layout.fillWidth: true
            Label { text: "Preset / Qualität:"; width: 100 }
            ComboBox {
                id: presetCombo
                Layout.fillWidth: true
                // Holt die Presets aus dem aktuell im Codec-Combo ausgewählten Objekt
                model: codecCombo.currentIndex >= 0 && availableCodecs[codecCombo.currentIndex] ? availableCodecs[codecCombo.currentIndex].presets : []
            }
        }

        Item { Layout.fillHeight: true } // Platzhalter
    }
}