import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: editDialog
    width: 480
    height: 420
    modal: true
    focus: true

    parent: Overlay.overlay
    x: (parent ? (parent.width - width) / 2 : 0)
    y: (parent ? (parent.height - height) / 2 : 0)

    closePolicy: Popup.CloseOnEscape

    property string categoryKey: ""
    property alias settingKey: txtKey.text
    property alias settingDescription: txtDesc.text
    property string settingUiPath: ""
    property string settingValue: ""
    property string settingDataType: "string"

    // Nur für die UI-Logik: Wurde der Dialog aus dem "Alle"-Tab heraus geöffnet?
    property bool isAllTabMode: false

    // Signal zum Speichern
    signal saveRequested(string key, string value, string categoryKey, string description, string uiPath, string dataType)

    // Methode zum Öffnen (Beim Bearbeiten)
    function openForEdit(key, value, desc, uiPath, dataType, catKey) {
        isAllTabMode = false;
        txtKey.text = key || "";
        settingValue = value || "";
        txtDesc.text = desc || "";
        settingUiPath = uiPath || "";
        categoryKey = catKey || "";

        var targetType = dataType || "string";
        var idx = cbType.indexOfValue(targetType);
        cbType.currentIndex = idx >= 0 ? idx : 0;

        editDialog.open();
    }

    // Methode zum Hinzufügen (catKey kann "all" sein oder ein echter Key)
    function openForAdd(catKey) {
        isAllTabMode = (catKey === "all" || !catKey);

        if (isAllTabMode) {
            // Wenn aus "all" geöffnet, nehmen wir als Vorauswahl die erste echte Kategorie
            var cats = settingsManager ? settingsManager.getCategories() : [];
            categoryKey = cats.length > 0 ? (cats[0].key || cats[0].categoryKey || "gen") : "gen";
        } else {
            // Ansonsten ist der übergebene catKey direkt die Zielkategorie
            categoryKey = catKey;
        }

        txtKey.text = "";
        settingValue = "";
        txtDesc.text = "";
        settingUiPath = "";
        cbType.currentIndex = 0; // Standard: "string"

        editDialog.open();
    }

    background: Rectangle {
        color: "#161c2b"
        border.color: colNeonCyan
        border.width: 1
        radius: 6

        Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
        Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    }

    contentItem: ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Überschrift
        Label {
            text: txtKey.text === "" ? "Setting hinzufügen" : "Setting bearbeiten"
            color: colNeonCyan
            font.bold: true
            font.pixelSize: 15
        }

        GridLayout {
            columns: 2
            Layout.fillWidth: true
            columnSpacing: 12
            rowSpacing: 10

            // 1. Kategorie (Immer ComboBox; entsperrt nur, wenn isAllTabMode true ist)
            Label { text: "Kategorie:"; color: "white"; font.pixelSize: 12 }
            ComboBox {
                id: cbCategory
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                model: settingsManager ? settingsManager.getCategories() : []
                textRole: "description"

                // Nur im "Alle"-Tab-Modus frei bedienbar, sonst gesperrt
                enabled: editDialog.isAllTabMode

                // Setzt beim Öffnen automatisch den richtigen Index passend zum categoryKey
                Component.onCompleted: updateIndex()
                onModelChanged: updateIndex()

                Connections {
                    target: editDialog
                    function onCategoryKeyChanged() {
                        cbCategory.updateIndex();
                    }
                }

                function updateIndex() {
                    for (var i = 0; i < count; ++i) {
                        var item = model[i];
                        if (item && (item.key === editDialog.categoryKey || item.categoryKey === editDialog.categoryKey)) {
                            currentIndex = i;
                            break;
                        }
                    }
                }

                background: Rectangle {
                    color: cbCategory.enabled ? "#10141e" : "#0d111a"
                    border.color: "#2f4268"
                    radius: 4
                }
                contentItem: Text {
                    text: cbCategory.displayText
                    color: cbCategory.enabled ? "white" : "#888888"
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                    font.pixelSize: 12
                }
            }

            // 2. Beschreibung
            Label { text: "Beschreibung:"; color: "white"; font.pixelSize: 12 }
            TextField {
                id: txtDesc
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                placeholderText: "z.B. Hauptschalter Timeout"
                color: "white"
                background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
            }

            // 3. Key
            Label { text: "Key:"; color: "white"; font.pixelSize: 12 }
            TextField {
                id: txtKey
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                placeholderText: "z.B. timeout_ms"
                color: "white"
                background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
            }

            // 4. Type
            Label { text: "Type:"; color: "white"; font.pixelSize: 12 }
            ComboBox {
                id: cbType
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                model: ["string", "int", "bool", "double", "optionset"]

                background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
                contentItem: Text {
                    text: cbType.displayText
                    color: "white"
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                    font.pixelSize: 12
                }
            }

            // 5. Wert
            Label { text: "Wert:"; color: "white"; font.pixelSize: 12 }
            Loader {
                id: valueLoader
                Layout.fillWidth: true
                Layout.preferredHeight: 32

                sourceComponent: {
                    switch (cbType.currentText) {
                        case "bool": return boolComponent;
                        case "optionset": return optionsetComponent;
                        case "int":
                        case "double": return numericComponent;
                        default: return stringComponent;
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }

        // Footer Buttons
        RowLayout {
            Layout.alignment: Qt.AlignRight
            spacing: 8

            Button {
                id: btnCancel
                Layout.preferredWidth: 100
                Layout.preferredHeight: 32
                contentItem: Text {
                    text: "Abbrechen"
                    color: colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                    font.pixelSize: 11
                }
                background: Rectangle {
                    border.color: colNeonCyan
                    border.width: 1
                    radius: 4
                    color: btnCancel.pressed ? "#090d14" : "#1b2436"
                }
                onClicked: editDialog.close()
            }

            Button {
                id: btnSave
                Layout.preferredWidth: 100
                Layout.preferredHeight: 32
                contentItem: Text {
                    text: "Speichern"
                    color: colNeonCyan
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.bold: true
                    font.pixelSize: 11
                }
                background: Rectangle {
                    border.color: colNeonCyan
                    border.width: 1
                    radius: 4
                    color: btnSave.pressed ? "#090d14" : "#1b2436"
                }
                onClicked: {
                    var finalValue = "";
                    if (cbType.currentText === "bool") {
                        finalValue = valueLoader.item.checked ? "true" : "false";
                    } else if (cbType.currentText === "optionset") {
                        finalValue = JSON.stringify({ "selected": valueLoader.item.currentText });
                    } else {
                        finalValue = valueLoader.item.text;
                    }

                    // Ermittle den echten technischen Key aus der ComboBox (falls im All-Modus geändert) oder fix
                    var finalCatKey = editDialog.categoryKey;
                    if (cbCategory.model && cbCategory.currentIndex >= 0) {
                        var selectedItem = cbCategory.model[cbCategory.currentIndex];
                        if (selectedItem) {
                            finalCatKey = selectedItem.key || selectedItem.categoryKey || finalCatKey;
                        }
                    }

                    editDialog.saveRequested(
                        txtKey.text,
                        finalValue,
                        finalCatKey, // <--- Sendet garantiert den echten technischen Key (z.B. "str")
                        txtDesc.text,
                        editDialog.settingUiPath,
                        cbType.currentText
                    );
                    editDialog.close();
                }
            }
        }
    }

    // --- Dynamische Komponenten für das Wert-Feld ---
    Component {
        id: stringComponent
        TextField {
            text: editDialog.settingValue
            color: "white"
            verticalAlignment: TextInput.AlignVCenter
            background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
        }
    }

    Component {
        id: numericComponent
        TextField {
            text: editDialog.settingValue
            color: "white"
            verticalAlignment: TextInput.AlignVCenter
            validator: DoubleValidator {}
            background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
        }
    }

    Component {
        id: boolComponent
        CheckBox {
            checked: editDialog.settingValue === "true"
            text: checked ? "True (Aktiv)" : "False (Inaktiv)"
            contentItem: Text {
                text: parent.text
                color: "white"
                leftPadding: parent.indicator.width + 6
                verticalAlignment: Text.AlignVCenter
                font.pixelSize: 12
            }
        }
    }

    Component {
        id: optionsetComponent
        ComboBox {
            id: cbOptions
            model: ["Option 1", "Option 2", "Option 3"]
            background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
            contentItem: Text {
                text: cbOptions.displayText
                color: "white"
                verticalAlignment: Text.AlignVCenter
                leftPadding: 8
                font.pixelSize: 12
            }
        }
    }
}