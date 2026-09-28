import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: settingsDialog
    width: 750
    height: 590
    modal: true
    focus: true

    property string currentCategory: "all"
    property bool isAdminMode: checkAdminMode()
    property var currentHooksModel: getHooksModel()
    property var selectedItem: null // Hält das aktuell ausgewählte Hook-Objekt

    parent: Overlay.overlay
    x: (parent ? (parent.width - width) / 2 : 0)
    y: (parent ? (parent.height - height) / 2 : 0)

    closePolicy: Popup.CloseOnEscape

    onOpened: {
        isAdminMode = checkAdminMode();
        currentHooksModel = getHooksModel();
        selectedItem = null;
    }

    onCurrentCategoryChanged: {
        currentHooksModel = getHooksModel();
        selectedItem = null;
    }

    function checkAdminMode() {
        if (!settingsManager) return true; // Fallback, falls der Manager nicht existiert

        // Ruft die Methode mit Kategorie "gen" und SettingKey "adminmode" auf
        var val = settingsManager.getSetting("gen", "adminmode");

        // Wenn der Key nicht existiert oder null/undefined ist, standardmäßig true zurückgeben
        if (val === undefined || val === null || val === "") {
            return true;
        }

        // Prüfen, ob der Wert einem Boolean oder String "true" entspricht
        return (val === "true" || val === true);
    }

    function getHooksModel() {
        if (!settingsManager) return [];
        var cats = settingsManager.getCategories();
        var rawHooks = settingsManager.getHooksByCategory("all");

        // Nach Kategorien gruppieren
        var grouped = {};
        for (var c = 0; c < cats.length; ++c) {
            grouped[cats[c].key] = {
                categoryKey: cats[c].key,
                categoryDesc: cats[c].description || cats[c].key,
                hooks: []
            };
        }

        var fallbackKey = "uncategorized";
        grouped[fallbackKey] = {
            categoryKey: fallbackKey,
            categoryDesc: "Sonstige",
            hooks: []
        };

        for (var h = 0; h < rawHooks.length; ++h) {
            var hook = rawHooks[h];

            // "adminmode" komplett aus der UI-Liste herausfiltern
            if (hook.settingKey === "adminmode") {
                continue;
            }

            var catKey = hook.categoryKey || fallbackKey;
            if (!grouped[catKey]) {
                grouped[catKey] = {
                    categoryKey: catKey,
                    categoryDesc: catKey,
                    hooks: []
                };
            }
            if (currentCategory === "all" || currentCategory === catKey) {
                grouped[catKey].hooks.push(hook);
            }
        }

        // In Array umwandeln und sortieren
        var result = [];
        for (var key in grouped) {
            if (grouped[key].hooks.length > 0) {
                result.push(grouped[key]);
            }
        }

        var catOrder = {};
        for (var i = 0; i < cats.length; ++i) {
            catOrder[cats[i].key] = i;
        }

        result.sort(function(a, b) {
            var posA = catOrder[a.categoryKey] !== undefined ? catOrder[a.categoryKey] : 999;
            var posB = catOrder[b.categoryKey] !== undefined ? catOrder[b.categoryKey] : 999;
            return posA - posB;
        });

        return result;
    }

    function getTabDescription(modelData) {
        if (!modelData) return "";
        var desc = modelData.description || modelData.name || modelData.label || modelData.title || "";
        return desc !== "" ? desc : modelData.key;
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

        RowLayout {
            Layout.fillWidth: true

            Label {
                text: "System-Einstellungen"
                color: colNeonCyan
                font.bold: true
                font.pixelSize: 16
            }
        }

        // --- DYNAMISCHER TAB-BEREICH ---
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

        // --- SPALTENHEADER ---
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
                    Layout.fillWidth: true
                }

                Label {
                    text: "Wert"
                    color: colNeonCyan
                    font.bold: true
                    font.pixelSize: 12
                    Layout.preferredWidth: 220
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

            model: settingsDialog.currentHooksModel

            header: Item { height: 8 }
            footer: Item { height: 8 }

            delegate: Item {
                id: categoryDelegate
                width: settingsListView.width

                property int itemHeight: 32
                property int itemSpacing: 6
                property var hooksList: modelData.hooks

                height: (hooksList.length * itemHeight) + ((hooksList.length - 1) * itemSpacing) + 24

                // Äußere Groupbox für die Kategorie mit dem dunklen Orange/Braunton
                Rectangle {
                    id: categoryGroupBox
                    anchors.fill: parent
                    anchors.topMargin: 8

                    color: "#2d1a08"
                    border.color: "#cc6600"
                    border.width: 1
                    radius: 4

                    // Kategorie-Badge oben auf dem Rahmen
                    Rectangle {
                        y: -10
                        x: 12
                        height: 16
                        width: catLabelText.implicitWidth + 12
                        color: "#2d1a08"
                        border.color: "#cc6600"
                        border.width: 1
                        radius: 2
                        z: 5

                        Text {
                            id: catLabelText
                            anchors.centerIn: parent
                            text: modelData.categoryDesc
                            color: "#ffaa33"
                            font.pixelSize: 9
                            font.bold: true
                        }
                    }
                }

                // Spalte mit allen Eintrags-Elementen dieser Kategorie
                Column {
                    anchors.fill: parent
                    anchors.topMargin: 16
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    anchors.bottomMargin: 8
                    spacing: categoryDelegate.itemSpacing

                    Repeater {
                        model: modelData.hooks

                        Item {
                            width: parent.width
                            height: 32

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
                                        Layout.fillWidth: true
                                        text: modelData.description || modelData.settingKey || ""
                                        color: "white"
                                        font.bold: true
                                        font.pixelSize: 12
                                        elide: Text.ElideRight
                                        verticalAlignment: Text.AlignVCenter
                                    }

                                    Loader {
                                        Layout.preferredWidth: 220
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

        // --- FOOTER ---
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 52
            color: "#10141e"
            border.color: "#2f4268"
            border.width: 1
            radius: 4

            RowLayout {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 8

                RowLayout {
                    id: adminContainer
                    spacing: 8
                    visible: settingsDialog.isAdminMode
                    Layout.alignment: Qt.AlignVCenter

                    Item {
                        Layout.preferredWidth: 26
                        Layout.preferredHeight: 36

                        Rectangle {
                            id: btnMoveUp
                            width: 26
                            height: 17
                            anchors.top: parent.top
                            anchors.left: parent.left

                            property bool canMove: settingsDialog.currentCategory !== "all" && settingsDialog.selectedItem !== null

                            color: canMove ? (mouseAreaUp.pressed ? "#090d14" : "#1b2436") : "#10141e"
                            border.color: canMove ? colNeonCyan : "#2f4268"
                            border.width: 1
                            radius: 2

                            Text {
                                anchors.centerIn: parent
                                text: "▲"
                                color: btnMoveUp.canMove ? colNeonCyan : "#2f4268"
                                font.pixelSize: 9
                            }

                            MouseArea {
                                id: mouseAreaUp
                                anchors.fill: parent
                                enabled: parent.canMove
                                onClicked: {
                                    var currentItem = settingsDialog.selectedItem;
                                    if (!currentItem) return;
                                    var oldId = currentItem.id;

                                    settingsManager.moveHookUp(oldId);
                                    settingsDialog.currentHooksModel = getHooksModel();
                                }
                            }
                        }

                        Rectangle {
                            id: btnMoveDown
                            width: 26
                            height: 17
                            anchors.bottom: parent.bottom
                            anchors.left: parent.left

                            property bool canMove: settingsDialog.currentCategory !== "all" && settingsDialog.selectedItem !== null

                            color: canMove ? (mouseAreaDown.pressed ? "#090d14" : "#1b2436") : "#10141e"
                            border.color: canMove ? colNeonCyan : "#2f4268"
                            border.width: 1
                            radius: 2

                            Text {
                                anchors.centerIn: parent
                                text: "▼"
                                color: btnMoveDown.canMove ? colNeonCyan : "#2f4268"
                                font.pixelSize: 9
                            }

                            MouseArea {
                                id: mouseAreaDown
                                anchors.fill: parent
                                enabled: parent.canMove
                                onClicked: {
                                    var currentItem = settingsDialog.selectedItem;
                                    if (!currentItem) return;
                                    var oldId = currentItem.id;

                                    settingsManager.moveHookDown(oldId);
                                    settingsDialog.currentHooksModel = getHooksModel();
                                }
                            }
                        }
                    }

                    Button {
                        id: btnAddModify
                        Layout.preferredWidth: 110
                        Layout.preferredHeight: 36

                        property bool hasSelection: settingsDialog.selectedItem !== null

                        contentItem: Text {
                            text: btnAddModify.hasSelection ? "Modify" : "Add"
                            color: colNeonCyan
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.bold: true
                            font.pixelSize: 12
                        }
                        background: Rectangle {
                            border.color: colNeonCyan
                            border.width: 1
                            radius: 4
                            color: btnAddModify.pressed ? "#090d14" : "#1b2436"
                        }
                        onClicked: {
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
                }

                Item { Layout.fillWidth: true }

                Button {
                    id: btnClose
                    Layout.preferredWidth: 120
                    Layout.preferredHeight: 36

                    contentItem: Text {
                        text: "Schließen"
                        color: colNeonCyan
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.bold: true
                        font.pixelSize: 12
                    }
                    background: Rectangle {
                        border.color: colNeonCyan
                        border.width: 1
                        radius: 4
                        color: btnClose.pressed ? "#090d14" : "#1b2436"
                    }
                    onClicked: settingsDialog.close()
                }
            }
        }
    }

    SettingEditDialog {
        id: settingEditDialog

        onSaveRequested: function(key, value, categoryKey, description, uiPath, dataType) {
            if (settingsManager) {
                settingsManager.saveSetting(key, value, categoryKey, description, uiPath, dataType);
                settingsDialog.currentHooksModel = getHooksModel();
                settingsDialog.selectedItem = null;
            }
        }
    }
}