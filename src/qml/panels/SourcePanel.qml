import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../dialogs"
import "../controls"
import "../themes"

/**
 * @brief SourcePanel QML-Komponente zur Anzeige und Steuerung der aktiven Laufwerke.
 * Eject-All Button perfekt auf Höhe des inneren Eject-Buttons ausgerichtet.
 */
Rectangle {
    id: pnlSource
    objectName: "sourcePanel"

    signal reloadRequested(string strPath)
    signal ejectRequested(string path)

    property string seriesTitle: ""
    property bool isModeLocked: (backend && backend.derWaechterImWasser) ? backend.derWaechterImWasser.modeLocked : false

    Layout.fillWidth: true
    Layout.preferredHeight: 96
    radius: uiRadius

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 0.03; color: "#10141e" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    DriveSelectDialog {
        id: driveSelectDialog
        anchors.centerIn: parent
        onDriveSelected: (device, dvdName) => {
                             var drive = activeDiscs[discTabs.currentIndex];
                             if (drive) {
                                 drive.ejectDisk();
                             }
                         }
    }

    property var activeDiscs: (backend && backend.derWaechterImWasser) ? backend.derWaechterImWasser.activeDrives : []
    property bool hasDiscs: activeDiscs.length > 0

    onActiveDiscsChanged: {
        if (hasDiscs && (discTabs.currentIndex < 0 || discTabs.currentIndex >= activeDiscs.length)) {
            discTabs.currentIndex = 0;
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 4

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            visible: !hasDiscs

            Text {
                anchors.centerIn: parent
                text: qsTr("Bitte legen Sie eine DVD ein")
                color: colNeonCyan
                font.pixelSize: 12
                font.bold: true
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: hasDiscs
            spacing: 8

            TronTabControl {
                id: discTabs
                Layout.fillWidth: true
                Layout.preferredHeight: 76

                tabTitles: {
                    var titles = [];
                    for (var i = 0; i < activeDiscs.length; ++i) {
                        var d = activeDiscs[i];
                        var title = (d && d.dvdTitle) ? d.dvdTitle.trim() : "";
                        if (title === "") {
                            var fallbackIdx = (d && d.discIndex > 0) ? d.discIndex : (i + 1);
                            title = qsTr("Disc %1").arg(fallbackIdx);
                        }
                        titles.push(title);
                    }
                    return titles;
                }

                currentIndex: 0

                Repeater {
                    model: activeDiscs.length

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 6
                            spacing: 6

                            Text {
                                text: qsTr("Source:")
                                color: colNeonCyan
                                font.pixelSize: 12
                                font.bold: true
                                Layout.preferredWidth: 50
                            }

                            TronTextBox {
                                id: txtSource
                                text: {
                                    var drive = activeDiscs[index];
                                    if (!drive) return "";
                                    return drive.mountPoint ? drive.mountPoint : drive.physicalDevicePath;
                                }
                                Layout.fillWidth: true
                                readOnly: true
                            }

                            Button {
                                id: btnEject
                                Layout.preferredWidth: 80
                                Layout.preferredHeight: 26
                                contentItem: Text {
                                    text: qsTr("eject")
                                    color: colNeonCyan
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.bold: true
                                }
                                background: Rectangle {
                                    border.color: colNeonCyan
                                    border.width: 1
                                    radius: uiRadius
                                    color: btnEject.pressed ? "#090d14" : "#1b2436"
                                }
                                onClicked: {
                                    var drive = activeDiscs[index];
                                    if (drive) {
                                        drive.ejectDisk();
                                    }
                                    pnlSource.ejectRequested(txtSource.text)
                                }
                            }
                        }
                    }
                }
            }

            // Rechter Bereich: Korrigierter Platzhalter oben, damit der Eject-All Button perfekt auf Höhe des inneren Eject-Buttons sitzt
            ColumnLayout {
                Layout.preferredWidth: 100
                Layout.fillHeight: true
                spacing: 0

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 42 // Feinjustiert auf die exakte Reiter-Höhe
                }

                Button {
                    id: btnEjectAll
                    Layout.fillWidth: true
                    Layout.preferredHeight: 26
                    enabled: hasDiscs
                    contentItem: Text {
                        text: qsTr("Eject All")
                        color: btnEjectAll.enabled ? colNeonCyan : "#555753"
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        font.bold: true
                    }
                    background: Rectangle {
                        border.color: btnEjectAll.enabled ? colNeonCyan : "#2e3436"
                        border.width: 1
                        radius: uiRadius
                        color: !btnEjectAll.enabled ? "#0a0e14" : (btnEjectAll.pressed ? "#090d14" : "#1b2436")
                    }
                    onClicked: {
                        if (backend && backend.derWaechterImWasser) {
                            backend.derWaechterImWasser.ejectAllDrives();
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }
        }
    }
}