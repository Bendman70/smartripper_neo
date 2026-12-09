import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../controls"

TronDialog {
    id: editDialog
    width: 480
    height: 420

    titleText: editDialog.settingKey === "" ? "Setting hinzufügen" : "Setting bearbeiten"

    showStandardButtons: true
    okButtonText: "SPEICHERN"
    cancelButtonText: "ABBRECHEN"

    onCancelClicked: editDialog.close()

    onOkClicked: {
        var finalValue = editDialog.settingValue;

        if (editDialog.settingDataType === "bool") {
            finalValue = (editDialog.settingValue === "true" || editDialog.settingValue === true) ? "true" : "false";
        }

        editDialog.saveRequested(
            editDialog.settingKey,
            finalValue,
            editDialog.categoryKey,
            editDialog.settingDescription,
            editDialog.settingUiPath,
            editDialog.settingDataType
        );
        editDialog.close();
    }

    // --- Root-Eigenschaften ---
    property string categoryKey: ""
    property string settingKey: ""
    property string settingDescription: ""
    property string settingUiPath: ""
    property string settingValue: ""
    property string settingDataType: "string"
    property bool isSecretSetting: false

    property bool isAllTabMode: false

    signal saveRequested(string key, string value, string categoryKey, string description, string uiPath, string dataType)

    function openForEdit(key, value, desc, uiPath, dataType, catKey, secret) {
        isAllTabMode = false;
        settingKey = key || "";
        settingValue = value || "";
        settingDescription = desc || "";
        settingUiPath = uiPath || "";
        categoryKey = catKey || "";
        settingDataType = dataType || "string";
        isSecretSetting = secret === true;

        editDialog.open();
    }

    function openForAdd(catKey) {
        isAllTabMode = (catKey === "all" || !catKey);

        if (isAllTabMode) {
            var cats = settingsManager ? settingsManager.getCategories() : [];
            categoryKey = cats.length > 0 ? (cats[0].key || cats[0].categoryKey || "gen") : "gen";
        } else {
            categoryKey = catKey;
        }

        settingKey = "";
        settingValue = "";
        settingDescription = "";
        settingUiPath = "";
        settingDataType = "string";
        isSecretSetting = false;

        editDialog.open();
    }

    // --- Inhaltsbereich ---
    contentComponent: ColumnLayout {
        spacing: 12

        GridLayout {
            columns: 2
            Layout.fillWidth: true
            columnSpacing: 12
            rowSpacing: 10

            // 1. Kategorie
            Label { text: "Kategorie:"; color: "white"; font.pixelSize: 12 }
            ComboBox {
                id: cbCategory
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                model: settingsManager ? settingsManager.getCategories() : []
                textRole: "description"

                enabled: editDialog.isAllTabMode

                Component.onCompleted: updateIndex()
                onModelChanged: updateIndex()
                onCurrentIndexChanged: {
                    if (currentIndex >= 0 && model && model[currentIndex]) {
                        var item = model[currentIndex];
                        editDialog.categoryKey = item.key || item.categoryKey || editDialog.categoryKey;
                    }
                }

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
                    border.color: cbCategory.activeFocus ? colNeonCyan : "#2f4268"
                    border.width: 1
                    radius: 4
                }

                contentItem: Text {
                    text: cbCategory.displayText
                    color: cbCategory.enabled ? "white" : "#888888"
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                    rightPadding: 24
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }

                indicator: Text {
                    x: cbCategory.width - width - 10
                    y: (cbCategory.height - height) / 2
                    text: "▼"
                    color: cbCategory.enabled ? colNeonCyan : "#555555"
                    font.pixelSize: 9
                }

                popup: Popup {
                    y: cbCategory.height + 2
                    width: cbCategory.width
                    implicitHeight: contentItem.implicitHeight > 150 ? 150 : contentItem.implicitHeight
                    padding: 1

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: cbCategory.popup.visible ? cbCategory.delegateModel : null
                        ScrollIndicator.vertical: ScrollIndicator {}
                    }

                    background: Rectangle {
                        color: "#161c2b"
                        border.color: colNeonCyan
                        border.width: 1
                        radius: 4
                    }
                }

                delegate: ItemDelegate {
                    width: cbCategory.width
                    height: 28
                    contentItem: Text {
                        text: model.description || ""
                        color: highlighted ? colNeonCyan : "white"
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }
                    background: Rectangle {
                        color: highlighted ? "#2200f0ff" : "transparent"
                    }
                    highlighted: cbCategory.highlightedIndex === index
                }
            }

            // 2. Beschreibung
            Label { text: "Beschreibung:"; color: "white"; font.pixelSize: 12 }
            TextField {
                id: txtDesc
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                placeholderText: "z.B. Hauptschalter Timeout"
                placeholderTextColor: "#667799"
                color: "white"
                font.pixelSize: 12
                text: editDialog.settingDescription
                onTextChanged: editDialog.settingDescription = text
                background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
            }

            // 3. Key
            Label { text: "Key:"; color: "white"; font.pixelSize: 12 }
            TextField {
                id: txtKey
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                placeholderText: "z.B. timeout_ms"
                placeholderTextColor: "#667799"
                color: "white"
                font.pixelSize: 12
                text: editDialog.settingKey
                onTextChanged: editDialog.settingKey = text
                background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
            }

            // 4. Type
            Label { text: "Type:"; color: "white"; font.pixelSize: 12 }
            ComboBox {
                id: cbType
                Layout.fillWidth: true
                Layout.preferredHeight: 32
                model: ["string", "int", "bool", "double", "optionset"]

                Component.onCompleted: {
                    var idx = indexOfValue(editDialog.settingDataType);
                    currentIndex = idx >= 0 ? idx : 0;
                }
                onActivated: {
                    editDialog.settingDataType = currentText;
                }

                Connections {
                    target: editDialog
                    function onSettingDataTypeChanged() {
                        var idx = cbType.indexOfValue(editDialog.settingDataType);
                        if (idx >= 0) cbType.currentIndex = idx;
                    }
                }

                background: Rectangle {
                    color: "#10141e"
                    border.color: cbType.activeFocus ? colNeonCyan : "#2f4268"
                    border.width: 1
                    radius: 4
                }

                contentItem: Text {
                    text: cbType.displayText
                    color: "white"
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                    rightPadding: 24
                    font.pixelSize: 12
                }

                indicator: Text {
                    x: cbType.width - width - 10
                    y: (cbType.height - height) / 2
                    text: "▼"
                    color: colNeonCyan
                    font.pixelSize: 9
                }

                popup: Popup {
                    y: cbType.height + 2
                    width: cbType.width
                    implicitHeight: contentItem.implicitHeight
                    padding: 1

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: cbType.popup.visible ? cbType.delegateModel : null
                    }

                    background: Rectangle {
                        color: "#161c2b"
                        border.color: colNeonCyan
                        border.width: 1
                        radius: 4
                    }
                }

                delegate: ItemDelegate {
                    width: cbType.width
                    height: 28
                    contentItem: Text {
                        text: modelData
                        color: highlighted ? colNeonCyan : "white"
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }
                    background: Rectangle {
                        color: highlighted ? "#2200f0ff" : "transparent"
                    }
                    highlighted: cbType.highlightedIndex === index
                }
            }

            // 5. Wert
            Label { text: "Wert:"; color: "white"; font.pixelSize: 12 }
            Loader {
                Layout.fillWidth: true
                Layout.preferredHeight: 32

                sourceComponent: {
                    switch (editDialog.settingDataType) {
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
    }

    // --- Dynamische Komponenten ---
    Component {
        id: stringComponent
        TextField {
            text: editDialog.settingValue
            onTextChanged: editDialog.settingValue = text
            color: "white"
            font.pixelSize: 12
            echoMode: editDialog.isSecretSetting ? TextInput.Password : TextInput.Normal
            verticalAlignment: TextInput.AlignVCenter
            background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
        }
    }

    Component {
        id: numericComponent
        TextField {
            text: editDialog.settingValue
            onTextChanged: editDialog.settingValue = text
            color: "white"
            font.pixelSize: 12
            verticalAlignment: TextInput.AlignVCenter
            validator: DoubleValidator {}
            background: Rectangle { color: "#10141e"; border.color: "#2f4268"; radius: 4 }
        }
    }

    Component {
        id: boolComponent
        CheckBox {
            id: chkBox
            checked: editDialog.settingValue === "true" || editDialog.settingValue === true
            onCheckedChanged: editDialog.settingValue = checked ? "true" : "false"
            text: checked ? "True (Aktiv)" : "False (Inaktiv)"

            indicator: Rectangle {
                implicitWidth: 16
                implicitHeight: 16
                x: chkBox.leftPadding
                y: parent.height / 2 - height / 2
                color: "#10141e"
                border.color: chkBox.hovered ? colNeonCyan : "#2f4268"
                border.width: 1
                radius: 3

                Rectangle {
                    width: 10
                    height: 10
                    anchors.centerIn: parent
                    color: colNeonCyan
                    visible: chkBox.checked
                    radius: 2
                }
            }

            contentItem: Text {
                text: chkBox.text
                color: "white"
                leftPadding: chkBox.indicator.width + 8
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

            Component.onCompleted: {
                editDialog.settingValue = JSON.stringify({ "selected": currentText });
            }
            onCurrentTextChanged: {
                editDialog.settingValue = JSON.stringify({ "selected": currentText });
            }

            background: Rectangle {
                color: "#10141e"
                border.color: cbOptions.activeFocus ? colNeonCyan : "#2f4268"
                border.width: 1
                radius: 4
            }

            contentItem: Text {
                text: cbOptions.displayText
                color: "white"
                verticalAlignment: Text.AlignVCenter
                leftPadding: 8
                rightPadding: 24
                font.pixelSize: 12
            }

            indicator: Text {
                x: cbOptions.width - width - 10
                y: (cbOptions.height - height) / 2
                text: "▼"
                color: colNeonCyan
                font.pixelSize: 9
            }

            popup: Popup {
                y: cbOptions.height + 2
                width: cbOptions.width
                implicitHeight: contentItem.implicitHeight
                padding: 1

                contentItem: ListView {
                    clip: true
                    implicitHeight: contentHeight
                    model: cbOptions.popup.visible ? cbOptions.delegateModel : null
                }

                background: Rectangle {
                    color: "#161c2b"
                    border.color: colNeonCyan
                    border.width: 1
                    radius: 4
                }
            }

            delegate: ItemDelegate {
                width: cbOptions.width
                height: 28
                contentItem: Text {
                    text: modelData
                    color: highlighted ? colNeonCyan : "white"
                    font.pixelSize: 12
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 8
                }
                background: Rectangle {
                    color: highlighted ? "#2200f0ff" : "transparent"
                }
                highlighted: cbOptions.highlightedIndex === index
            }
        }
    }
}