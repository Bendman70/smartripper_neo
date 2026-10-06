import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../controls"

TronDialog {
    id: settingsDialog
    width: 750
    height: 590
    parent: Overlay.overlay
    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? (parent.height - height) / 2 : 0

    titleText: "System-Einstellungen"

    showStandardButtons: true
    showOkButton: false
    showCancelButton: true
    cancelButtonText: "Schließen"

    property string currentCategory: "all"
    property bool isAdminMode: checkAdminMode()
    property var currentSettingsModel: settingsManager ? settingsManager.getSettingsByCategory() : []
    property var selectedItem: null

    Connections {
        target: settingsManager

        function onSettingsChanged() {
            var newModel = settingsManager.getSettingsByCategory();
            settingsDialog.currentSettingsModel = [];
            settingsDialog.currentSettingsModel = newModel;
            settingsDialog.isAdminMode = checkAdminMode();

            settingsListView.model = [];
            settingsListView.model = settingsDialog.currentSettingsModel;
        }

        function onCategoriesChanged() {
            var newModel = settingsManager.getSettingsByCategory();
            settingsDialog.currentSettingsModel = [];
            settingsDialog.currentSettingsModel = newModel;

            settingsListView.model = [];
            settingsListView.model = settingsDialog.currentSettingsModel;
        }
    }

    onOpened: {
        isAdminMode = checkAdminMode();
        currentSettingsModel = getSettingsModel();
        selectedItem = null;
    }

    onCurrentCategoryChanged: {
        currentSettingsModel = getSettingsModel();
        selectedItem = null;
    }

    onCancelClicked: {
        settingsDialog.close();
    }

    onOkClicked: {
        settingsDialog.close();
    }

    function checkAdminMode() {
        if (!settingsManager) return true;
        var val = settingsManager.getSetting("gen", "adminmode");
        if (val === undefined || val === null || val === "") {
            return true;
        }
        return (val === "true" || val === true);
    }

    function getSettingsModel() {
        if (!settingsManager) return [];
        var cats = settingsManager.getCategories();
        var rawSettings = settingsManager.getSettingsByCategory("all");

        var grouped = {};
        for (var c = 0; c < cats.length; ++c) {
            grouped[cats[c].key] = {
                categoryKey: cats[c].key,
                categoryDesc: cats[c].description || cats[c].key,
                settings: []
            };
        }

        var fallbackKey = "uncategorized";
        grouped[fallbackKey] = {
            categoryKey: fallbackKey,
            categoryDesc: "Sonstige",
            settings: []
        };

        for (var h = 0; h < rawSettings.length; ++h) {
            var setting = rawSettings[h];

            if (setting.settingKey === "adminmode") {
                continue;
            }

            var catKey = setting.categoryKey || fallbackKey;
            if (!grouped[catKey]) {
                grouped[catKey] = {
                    categoryKey: catKey,
                    categoryDesc: catKey,
                    settings: []
                };
            }
            if (currentCategory === "all" || currentCategory === catKey) {
                grouped[catKey].settings.push(setting);
            }
        }

        var result = [];
        for (var key in grouped) {
            if (grouped[key].settings.length > 0) {
                result.push(grouped[key]);
            }
        }

        return result;
    }

    function getTabDescription(modelData) {
        if (!modelData) return "";
        var desc = modelData.description || modelData.name || modelData.label || modelData.title || "";
        return desc !== "" ? desc : modelData.key;
    }

    // Übergabe der dialogspezifischen Up/Down- und Admin-Buttons in die standardisierte TronButtonBar
    buttonsModel: [
        {
            isUpDownGroup: true,
            onUpClicked: function() {
                var currentItem = settingsDialog.selectedItem;
                if (!currentItem) return;
                settingsManager.moveSettingUp(currentItem.id);
                settingsDialog.currentSettingsModel = getSettingsModel();
                settingsListView.forceLayout();
            },
            onDownClicked: function() {
                var currentItem = settingsDialog.selectedItem;
                if (!currentItem) return;
                settingsManager.moveSettingDown(currentItem.id);
                settingsDialog.currentSettingsModel = getSettingsModel();
                settingsListView.forceLayout();
            }
        },
        {
            text: settingsDialog.selectedItem !== null ? "Modify" : "Add",
            width: 100,
            height: 26,
            onClicked: function() {
                if (settingsDialog.selectedItem) {
                    var itemCat = settingsDialog.selectedItem.categoryKey || currentCategory;
                    settingEditDialog.openForEdit(
                                settingsDialog.selectedItem.settingKey || "",
                                settingsDialog.selectedItem.value || "",
                                settingsDialog.selectedItem.description || "",
                                settingsDialog.selectedItem.uiPath || "",
                                settingsDialog.selectedItem.dataType || "string",
                                itemCat
                                );
                } else {
                    settingEditDialog.openForAdd(currentCategory);
                }
            }
        }
    ]

    contentComponent: ColumnLayout {
        anchors.fill: parent
        spacing: 12

        // --- 1. DYNAMISCHER TAB-BEREICH ---
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 44
            color: "#10141e"
            border.color: "#2f4268"
            border.width: 1
            radius: 4

            Flickable {
                id: tabFlickable
                anchors.fill: parent
                anchors.margins: 6
                contentWidth: tabRow.implicitWidth
                contentHeight: height
                interactive: true
                clip: true

                RowLayout {
                    id: tabRow
                    height: parent.height
                    spacing: 6

                    Button {
                        id: btnAll
                        property string categoryKey: "all"
                        text: "Alle"
                        property bool isActive: settingsDialog.currentCategory === categoryKey

                        Layout.preferredHeight: 30
                        Layout.minimumWidth: 60

                        contentItem: Text {
                            text: btnAll.text
                            color: btnAll.isActive ? colTextDark : colNeonCyan
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.bold: true
                            font.pixelSize: 11
                        }
                        background: Rectangle {
                            border.color: colNeonCyan
                            border.width: 1
                            radius: 4
                            color: btnAll.isActive ? colNeonCyan : (btnAll.pressed ? "#090d14" : "#1b2436")
                        }
                        onClicked: settingsDialog.currentCategory = "all"
                    }

                    Repeater {
                        model: settingsManager ? settingsManager.getCategories() : []

                        Button {
                            id: tabButton
                            property string categoryKey: modelData && modelData.key ? modelData.key : ""
                            property string categoryDesc: getTabDescription(modelData)

                            text: categoryDesc
                            property bool isActive: settingsDialog.currentCategory === categoryKey

                            Layout.preferredHeight: 30
                            Layout.minimumWidth: 70

                            contentItem: Text {
                                text: tabButton.categoryDesc
                                color: tabButton.isActive ? colTextDark : colNeonCyan
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                font.bold: true
                                font.pixelSize: 11
                            }
                            background: Rectangle {
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 4
                                color: tabButton.isActive ? colNeonCyan : (tabButton.pressed ? "#090d14" : "#1b2436")
                            }

                            onClicked: {
                                settingsDialog.currentCategory = tabButton.categoryKey;
                            }
                        }
                    }
                }
            }
        }

        // --- SPALTENHEADER (1/3 Beschreibung, 2/3 Wert) ---
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            color: "#1b2436"
            border.color: "#2f4268"
            border.width: 1
            radius: 4

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 10

                Label {
                    text: "Beschreibung"
                    color: colNeonCyan
                    font.bold: true
                    font.pixelSize: 12
                    Layout.preferredWidth: (parent.width - 34) * 0.33
                }

                Label {
                    text: "Wert"
                    color: colNeonCyan
                    font.bold: true
                    font.pixelSize: 12
                    Layout.preferredWidth: (parent.width - 34) * 0.67
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }

        // --- LISTVIEW ---
        ListView {
            id: settingsListView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 12

            model: settingsDialog.currentSettingsModel

            header: Item { height: settingsDialog.currentCategory === "all" ? 12 : 4 }
            footer: Item { height: 8 }

            delegate: TronGroupBox {
                width: settingsListView.width
                categoryTitle: modelData.categoryDesc
                showFrame: settingsDialog.currentCategory === "all"

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: modelData.settings

                        Item {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 32

                            Rectangle {
                                id: itemContentRect
                                anchors.fill: parent

                                property bool isSelected: settingsDialog.selectedItem && settingsDialog.selectedItem.id === modelData.id

                                color: isSelected ? "#3a2510" : "#10141e"
                                border.color: isSelected ? "#ff8800" : "#2f4268"
                                border.width: 1
                                radius: 4

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        if (settingsDialog.selectedItem && settingsDialog.selectedItem.id === modelData.id) {
                                            settingsDialog.selectedItem = null;
                                        } else {
                                            settingsDialog.selectedItem = modelData;
                                        }
                                    }
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 10

                                    Label {
                                        Layout.preferredWidth: (parent.width - 20) * 0.33
                                        text: modelData.description || modelData.settingKey || ""
                                        color: "white"
                                        font.bold: true
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    Loader {
                                        Layout.preferredWidth: (parent.width - 20) * 0.67
                                        Layout.preferredHeight: parent.height

                                        sourceComponent: (modelData.dataType === "bool") ? boolViewComponent : textViewComponent

                                        Component {
                                            id: textViewComponent
                                            Label {
                                                color: "white"
                                                text: modelData.value || ""
                                                elide: Text.ElideRight
                                                verticalAlignment: Text.AlignVCenter
                                                font.pixelSize: 12
                                            }
                                        }

                                        Component {
                                            id: boolViewComponent
                                            CheckBox {
                                                checked: (modelData.value === "true" || modelData.value === true)
                                                enabled: false
                                                text: checked ? "True" : "False"
                                                contentItem: Text {
                                                    text: parent.text
                                                    color: "white"
                                                    leftPadding: parent.indicator.width + 6
                                                    verticalAlignment: Text.AlignVCenter
                                                    font.pixelSize: 12
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    SettingEditDialog {
        id: settingEditDialog

        onSaveRequested: function(key, value, categoryKey, description, uiPath, dataType) {
            if (settingsManager) {
                settingsManager.saveSetting(key, value, categoryKey, description, uiPath, dataType);
                settingsDialog.currentSettingsModel = getSettingsModel();
                settingsListView.forceLayout();
                settingsDialog.selectedItem = null;
            }
        }
    }
}