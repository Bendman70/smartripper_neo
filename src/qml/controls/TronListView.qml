import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../themes"

Rectangle {
    id: root
    color: "transparent"

    property alias model: listView.model
    property string headerText: ""
    property int selectedIndex: -1

    property string displayRole: "label"
    property string enabledRole: "hasResults"
    property var columns: []

    signal itemClicked(int index, var modelData)
    signal fieldEdited(int index, string fieldKey, string newValue)

    // Wiederverwendbares Edit-Popup für längere Texte / Beschreibungen
    TronEditPopup {
        id: globalEditPopup
        onSaved: (newText) => {
                     if (selectedIndex >= 0) {
                         var item = listView.model[selectedIndex];
                         var key = item ? (item["fieldName"] || item["role"] || "") : "";
                         root.fieldEdited(selectedIndex, key, newText);
                     }
                 }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 4
        spacing: 4

        RowLayout {
            Layout.fillWidth: true
            visible: headerText !== ""
            Text {
                text: root.headerText
                color: colNeonCyan
                font.pixelSize: 11
                font.bold: true
                Layout.fillWidth: true
            }
        }

        ListView {
            id: listView
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2

            delegate: Rectangle {
                id: delegateRect
                width: listView.width

                property var itemData: model.modelData !== undefined ? model.modelData : model

                property bool isCoverRow: itemData["fieldName"] === "Cover" || itemData["fieldName"] === "coverData" || itemData["fieldName"] === "CoverDataBin"
                property bool isSynopsisRow: itemData["fieldName"] === "Beschreibung" || itemData["fieldName"] === "synopsis" || (itemData["fieldName"] !== undefined && itemData["fieldName"].toLowerCase().indexOf("beschreibung") !== -1)

                property bool isEpisodeRow: itemData["fieldName"] !== undefined && itemData["fieldName"].indexOf("Staffel ") === 0
                property bool isMultiLine: isSynopsisRow || isEpisodeRow

                height: isCoverRow ? 90 : (isMultiLine ? Math.max(28, descMeasureText.implicitHeight + 8) : 28)

                property bool isEnabled: {
                    if (itemData[root.enabledRole] !== undefined) return itemData[root.enabledRole];
                    if (itemData.hasResults !== undefined) return itemData.hasResults;
                    return true;
                }

                color: (root.selectedIndex === index) ? "#1e3a5f" : (mouseArea.containsMouse ? "#162032" : "#0c121d")
                border.color: (root.selectedIndex === index) ? colNeonCyan : "#2f4268"
                border.width: 1
                radius: 2

                Text {
                    id: descMeasureText
                    visible: false
                    width: listView.width - 150
                    text: itemData["fieldValue"] !== undefined ? itemData["fieldValue"] : ""
                    font.pixelSize: 11
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 8

                    Loader {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        sourceComponent: isCoverRow ? coverComp : (root.columns.length > 0 ? multiColumnComp : singleColumnComp)
                    }
                }

                Component {
                    id: coverComp
                    RowLayout {
                        spacing: 10
                        Text {
                            text: itemData["fieldName"] || "Cover"
                            color: colNeonCyan
                            font.pixelSize: 11
                            font.bold: true
                            Layout.preferredWidth: 110
                        }
                        Image {
                            Layout.preferredWidth: 50
                            Layout.preferredHeight: 75
                            fillMode: Image.PreserveAspectFit
                            source: {
                                var val = itemData["fieldValue"];
                                if (val && val.length > 0) {
                                    return "data:image/jpeg;base64," + val;
                                }
                                return "";
                            }
                        }
                    }
                }

                Component {
                    id: singleColumnComp
                    Text {
                        text: {
                            if (itemData[root.displayRole] !== undefined) return itemData[root.displayRole];
                            if (itemData.label !== undefined) return itemData.label;
                            if (itemData.providerName !== undefined) return itemData.providerName;
                            return "";
                        }
                        color: isEnabled ? colNeonCyan : "#556677"
                        font.pixelSize: 11
                        font.bold: isEnabled
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                    }
                }

                Component {
                    id: multiColumnComp
                    RowLayout {
                        spacing: 10
                        Repeater {
                            model: root.columns
                            delegate: Item {
                                Layout.preferredWidth: modelData.width ? modelData.width : -1
                                Layout.fillWidth: modelData.width ? false : true
                                Layout.fillHeight: true

                                Loader {
                                    anchors.fill: parent
                                    sourceComponent: isMultiLine ? synopsisReadComp : ((modelData.editable && itemData.editable) ? editComp : readComp)

                                    property string keyName: modelData.role || ""
                                    property string valText: itemData[modelData.role] !== undefined ? itemData[modelData.role] : ""

                                    Component {
                                        id: readComp
                                        Text {
                                            text: valText
                                            color: modelData.color || "#ffffff"
                                            font.pixelSize: 11
                                            font.bold: modelData.bold || false
                                            verticalAlignment: Text.AlignVCenter
                                            elide: Text.ElideRight
                                        }
                                    }

                                    Component {
                                        id: synopsisReadComp
                                        Item {
                                            anchors.fill: parent
                                            Text {
                                                anchors.fill: parent
                                                anchors.topMargin: 4
                                                anchors.bottomMargin: 4
                                                text: valText
                                                color: modelData.color || "#ffffff"
                                                font.pixelSize: 11
                                                wrapMode: Text.WordWrap
                                                elide: Text.ElideNone
                                                verticalAlignment: Text.AlignVCenter
                                            }
                                        }
                                    }

                                    Component {
                                        id: editComp
                                        TextInput {
                                            text: valText
                                            color: "#ffffff"
                                            font.pixelSize: 11
                                            selectByMouse: true
                                            verticalAlignment: TextInput.AlignVCenter
                                            onEditingFinished: {
                                                root.fieldEdited(index, keyName, text);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                MouseArea {
                    id: mouseArea
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: isEnabled
                    onClicked: {
                        root.selectedIndex = index;
                        root.itemClicked(index, itemData);
                    }
                    onDoubleClicked: {
                        root.selectedIndex = index;
                        if (itemData["editable"] === true) {
                            globalEditPopup.fieldName = itemData["fieldName"] || "Eintrag";
                            globalEditPopup.initialText = itemData["fieldValue"] || "";

                            // Berechne die Unterkante des Eintrags relativ zum ListView-Root
                            var globalPos = delegateRect.mapToItem(root, 0, delegateRect.height + 4);
                            globalEditPopup.openAt(globalPos.x, globalPos.y, root.width, root.height);
                        }
                    }                }
            }
        }
    }
}