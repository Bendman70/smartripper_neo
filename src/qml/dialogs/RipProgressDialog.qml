import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../controls"

TronDialog {
    id: ripProgressDialog

    readonly property int boxWidth: 340
    readonly property int boxHeight: 300

    // Anzahl der aktiven RipManager direkt vom Wächter über die Facade ermitteln
    readonly property int activeDiskCount: (backend && backend.derWaechterImWasser && backend.derWaechterImWasser.activeRipManagers) ? backend.derWaechterImWasser.activeRipManagers.length : 0

    // Automatisches Schließen, wenn aktive Rip-Vorgänge beendet sind
    onActiveDiskCountChanged: {
        if (activeDiskCount === 0 && ripProgressDialog.visible) {
            ripProgressDialog.close();
        }
    }

    readonly property int discColumns: activeDiskCount > 2 ? 2 : (activeDiskCount > 0 ? activeDiskCount : 1)
    readonly property int discRows: Math.ceil(activeDiskCount / discColumns)

    // Dynamisches Schrumpfen des Dialogs passend zur Anzahl der verbleibenden GroupBoxes
    width: discColumns * boxWidth + 36
    height: Math.max(260, discRows * boxHeight + 70)

    titleText: "Hole Videodaten ins Projekt"

    showStandardButtons: true
    showCancelButton: true
    showOkButton: false
    cancelButtonText: "STOP"

    contentComponent: Item {
        anchors.fill: parent

        RowLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 12

            // Flexibles Grid für die verbleibenden RipManager-Groupboxes
            GridLayout {
                Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
                Layout.fillWidth: true
                Layout.fillHeight: true
                columns: ripProgressDialog.discColumns
                rowSpacing: 12
                columnSpacing: 12

                Repeater {
                    // Direktes Binden an die aktiven RipManager über die Facade und den Wächter
                    model: (backend && backend.derWaechterImWasser) ? backend.derWaechterImWasser.activeRipManagers : null

                    delegate: TronGroupBox {
                        Layout.preferredWidth: ripProgressDialog.boxWidth
                        Layout.preferredHeight: ripProgressDialog.boxHeight
                        Layout.fillHeight: true

                        // modelData ist hier direkt der RipManager-Pointer
                        categoryTitle: {
                            if (!modelData) return "Disc " + (index + 1);

                            // Da modelData der RipManager ist, prüfen wir das zugehörige Laufwerk
                            var title = "";
                            // Wir greifen direkt über die Laufwerks-Eigenschaft zu, falls vorhanden,
                            // oder leiten es über den Index ab.
                            // Da der RipManager den DriveManager hält, können wir über eine kleine Q_INVOKABLE oder Property-Methode gehen,
                            // oder wir nutzen direkt den Titel aus der aktiven Liste des Wächters:
                            var activeDrives = backend && backend.derWaechterImWasser ? backend.derWaechterImWasser.activeDrives : [];
                            if (activeDrives[index] && activeDrives[index].dvdTitle) {
                                title = activeDrives[index].dvdTitle.trim();
                            }

                            if (title === "") {
                                var fallbackIdx = (modelData.discIndex > 0) ? modelData.discIndex : (index + 1);
                                title = qsTr("Disc %1").arg(fallbackIdx);
                            }
                            return title;
                        }
                        showFrame: true

                        ColumnLayout {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            spacing: 6

                            // --- Kompakter Infobereich im 3-Zeilen / 2-Spalten-Layout ---
                            GridLayout {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                columns: 2
                                rowSpacing: 2
                                columnSpacing: 10

                                // 1. Zeile: Input (links) | Output (rechts)
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "Input:"; color: colTextLight; font.pixelSize: 11 }
                                    Item { Layout.fillWidth: true }
                                    Text { text: modelData ? (Number(modelData.inputKb / 1024.0).toFixed(1) + " MB") : "0.0 MB"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 11 }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "Output:"; color: colTextLight; font.pixelSize: 11 }
                                    Item { Layout.fillWidth: true }
                                    Text { text: modelData ? (Number(modelData.outputKb / 1024.0).toFixed(1) + " MB") : "0.0 MB"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 11 }
                                }

                                // 2. Zeile: Elapsed (links) | Remaining (rechts)
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "Elapsed:"; color: colTextLight; font.pixelSize: 11 }
                                    Item { Layout.fillWidth: true }
                                    Text { text: modelData ? modelData.elapsedTimeStr : "00:00"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 11 }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "Remaining:"; color: colTextLight; font.pixelSize: 11 }
                                    Item { Layout.fillWidth: true }
                                    Text { text: modelData ? modelData.remainingTimeStr : "--:--"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 11 }
                                }

                                // 3. Zeile: Speed (links) | DVD-Speed (rechts)
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "Speed:"; color: colTextLight; font.pixelSize: 11 }
                                    Item { Layout.fillWidth: true }
                                    Text { text: modelData ? (Number(modelData.speedKbS).toFixed(1) + " KB/s") : "0.0 KB/s"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 11 }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "DVD-Speed:"; color: colTextLight; font.pixelSize: 11 }
                                    Item { Layout.fillWidth: true }
                                    Text { text: modelData ? (Number(modelData.dvdSpeedMultiplier).toFixed(1) + "x") : "0.0x"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 11 }
                                }
                            }

                            // Fortschrittsbalken pro Disc
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 2
                                TronProgressBar {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 5
                                    value: modelData ? (modelData.progressPercent / 100.0) : 0.0
                                }
                            }

                            Text { text: "Output-file"; color: colTextLight; font.pixelSize: 11; font.bold: true }

                            // Dateiliste der geschriebenen .ts-Dateien für diesen RipManager
                            ListView {
                                id: listViewTsFiles
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true

                                model: modelData ? modelData.writtenFilesModel : null

                                onCountChanged: {
                                    if (count > 0) {
                                        currentIndex = count - 1;
                                        positionViewAtIndex(currentIndex, ListView.Contain);
                                    }
                                }

                                delegate: Rectangle {
                                    width: listViewTsFiles.width
                                    height: 26
                                    color: (ListView.isCurrentItem || index === listViewTsFiles.count - 1) ? "#1b2436" : "transparent"
                                    border.color: (ListView.isCurrentItem || index === listViewTsFiles.count - 1) ? colNeonBlue : "transparent"
                                    border.width: 1
                                    radius: 2

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: 4
                                        spacing: 4

                                        Text {
                                            text: modelData.fileName || ""
                                            color: (index === listViewTsFiles.count - 1) ? colNeonCyan : colTextLight
                                            font.family: "Monospace"
                                            font.pixelSize: 10
                                            Layout.fillWidth: true
                                            elide: Text.ElideMiddle
                                        }
                                        Text {
                                            text: Math.round((modelData.progress || 0.0) * 100) + "%"
                                            color: colNeonCyan
                                            font.family: "Monospace"
                                            font.pixelSize: 10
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

    onCancelClicked: {
        if (backend && backend.derWaechterImWasser && backend.derWaechterImWasser.activeRipManagers) {
            var managers = backend.derWaechterImWasser.activeRipManagers;
            for (var i = 0; i < managers.length; ++i) {
                managers[i].cancelRip();
            }
        }
        ripProgressDialog.close();
    }
}