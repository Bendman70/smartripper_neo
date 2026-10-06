import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../controls"

TronDialog {
    id: ripProgressDialog
    width: 660
    height: 420

    titleText: "RIP IN PROGRESS"

    showStandardButtons: true
    showCancelButton: true
    showOkButton: false
    cancelButtonText: "STOP"

    contentComponent: Item {
        anchors.fill: parent

        ColumnLayout {
            anchors.fill: parent
            anchors.topMargin: 16
            anchors.bottomMargin: 16
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16

                // Target TronGroupBox (Links) - 50% Breite
                TronGroupBox {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    categoryTitle: "Target"
                    showFrame: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 6

                        Text { text: "Output-file"; color: colTextLight; font.pixelSize: 12 }

                        ListView {
                            id: listViewTsFiles
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: backend && backend.ripManager ? backend.ripManager.writtenFilesModel : null

                            onCountChanged: {
                                if (count > 0) {
                                    currentIndex = count - 1;
                                    positionViewAtIndex(currentIndex, ListView.Contain);
                                }
                            }

                            delegate: Rectangle {
                                width: listViewTsFiles.width
                                height: 32
                                color: (ListView.isCurrentItem || index === listViewTsFiles.count - 1) ? "#1b2436" : "transparent"
                                border.color: (ListView.isCurrentItem || index === listViewTsFiles.count - 1) ? colNeonBlue : "transparent"
                                border.width: 1
                                radius: 2

                                ColumnLayout {
                                    anchors.fill: parent
                                    anchors.margins: 4
                                    spacing: 2

                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            text: modelData.fileName || ""
                                            color: (index === listViewTsFiles.count - 1) ? colNeonCyan : colTextLight
                                            font.family: "Monospace"
                                            font.pixelSize: 11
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

                                    TronProgressBar {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 5
                                        value: modelData.progress || 0.0
                                    }
                                }
                            }
                        }
                    }
                }

                // Copy-Info TronGroupBox (Rechts) - 50% Breite
                TronGroupBox {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    categoryTitle: "Copy - Info"
                    showFrame: true

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            rowSpacing: 4
                            columnSpacing: 20

                            // 1. Input (MB)
                            Text { text: "Input:"; color: colTextLight; font.pixelSize: 12 }
                            Text { text: backend && backend.ripManager ? (Number(backend.ripManager.inputKb / 1024.0).toFixed(1) + " MB") : "0.0 MB"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 12 }

                            // 2. Output (MB)
                            Text { text: "Output:"; color: colTextLight; font.pixelSize: 12 }
                            Text { text: backend && backend.ripManager ? (Number(backend.ripManager.outputKb / 1024.0).toFixed(1) + " MB") : "0.0 MB"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 12 }

                            // 3. Elapsed (mm:ss)
                            Text { text: "Elapsed:"; color: colTextLight; font.pixelSize: 12 }
                            Text { text: backend && backend.ripManager ? backend.ripManager.elapsedTimeStr : "00:00"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 12 }

                            // 4. Remaining (mm:ss)
                            Text { text: "Remaining:"; color: colTextLight; font.pixelSize: 12 }
                            Text { text: backend && backend.ripManager ? backend.ripManager.remainingTimeStr : "--:--"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 12 }

                            // 5. Speed (kB/s)
                            Text { text: "Speed:"; color: colTextLight; font.pixelSize: 12 }
                            Text { text: backend && backend.ripManager ? (Number(backend.ripManager.speedKbS).toFixed(1) + " KB/s") : "0.0 KB/s"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 12 }

                            // 6. DVD-Speed (z.B. 2.2x)
                            Text { text: "DVD-Speed:"; color: colTextLight; font.pixelSize: 12 }
                            Text { text: backend && backend.ripManager ? (Number(backend.ripManager.dvdSpeedMultiplier).toFixed(1) + "x") : "0.0x"; color: colNeonCyan; font.family: "Monospace"; font.pixelSize: 12 }
                        }

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                        }

                        // DVD-Speed Balken
                        TronProgressBar {
                            id: pgbDvdSpeed
                            value: backend && backend.ripManager ? (backend.ripManager.dvdSpeedMultiplier / 16.0) : 0.0
                            Layout.fillWidth: true
                            Layout.preferredHeight: 8
                        }

                        // Gesamt-Progressbar ganz unten
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: "Progress: " + (backend && backend.ripManager ? Number(backend.ripManager.progressPercent).toFixed(0) : 0) + "%"
                                color: colNeonCyan
                                font.pixelSize: 12
                            }
                            TronProgressBar {
                                id: pgbRipModal
                                value: backend && backend.ripManager ? (backend.ripManager.progressPercent / 100.0) : 0.0
                                Layout.fillWidth: true
                                Layout.preferredHeight: 12
                            }
                        }
                    }
                }
            }
        }
    }

    onCancelClicked: {
        if (backend && backend.ripManager) {
            backend.ripManager.cancelRip();
        }
        ripProgressDialog.close();
    }
}