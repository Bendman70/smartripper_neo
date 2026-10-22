import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt.labs.folderlistmodel
import "../controls"

TronDialog {
    id: root

    width: 550
    height: 420

    // Kompatibilitäts-Alias, damit wir in ButtonbarPanel "title:" nutzen können
    property alias title: root.titleText

    property bool isSaveMode: true
    property var nameFilters: ["*.xml"]
    property string virtualRootFolder: ""
    property string currentFileName: "session.xml"

    signal accepted(string fileUrl)
    signal rejected()

    // --- TronDialog Basis-Einstellungen ---
    okButtonText: isSaveMode ? "SPEICHERN" : "LADEN"
    cancelButtonText: "ABBRECHEN"
    showOkButton: true
    showCancelButton: true
    showCloseButton: true

    // Dynamischer Titel je nach Modus für die TronTitleBar
    titleText: isSaveMode ? "SESSION SPEICHERN" : "SESSION LADEN"

    // Setzt das Modell beim Öffnen korrekt auf den Ankerpunkt
    onOpened: {
        if (root.virtualRootFolder !== "") {
            folderModel.folder = root.virtualRootFolder;
        }
    }

    // --- Signale der TronButtonBar abgreifen ---
    onOkClicked: {
        acceptSelection();
    }

    onCancelClicked: {
        root.rejected();
        root.close();
    }

    // --- DATEISYSTEM-MODELL ---
    FolderListModel {
        id: folderModel
        folder: root.virtualRootFolder
        rootFolder: root.virtualRootFolder // Das Sandboxing!
        nameFilters: root.nameFilters
        showDirs: true
        showDotAndDotDot: true
        sortField: FolderListModel.Type
    }

    // --- INHALT FÜR DEN TRON-DIALOG ---
    contentComponent: Component {
        ColumnLayout {
            anchors.fill: parent
            spacing: 10

            // ==========================================
            // PFAD-ANZEIGE
            // ==========================================
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 28
                Layout.topMargin: 5 // Kleiner Abstand zur Titlebar
                color: "#0c121d"
                border.color: "#2f4268"
                border.width: 1
                radius: 2

                Text {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    text: folderModel.folder.toString().replace("file://", "")
                    color: "#c5c6c7"
                    font.pixelSize: 11
                    font.family: "Monospace"
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideLeft
                }
            }

            // ==========================================
            // DATEI-LISTE (Mit intelligentem ".." Eintrag)
            // ==========================================
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#05080c"
                border.color: "#2f4268"
                border.width: 1
                radius: 2
                clip: true

                ListView {
                    id: fileListView
                    anchors.fill: parent
                    anchors.margins: 2
                    model: folderModel
                    spacing: 1

                    delegate: Rectangle {
                        id: delegateRect
                        width: fileListView.width

                        // Logik für . und ..
                        readonly property bool isDot: fileName === "."
                        readonly property bool isDotDot: fileName === ".."
                        readonly property bool isAtRoot: folderModel.folder.toString() === root.virtualRootFolder

                        visible: !isDot && !(isDotDot && isAtRoot)
                        implicitHeight: visible ? 26 : 0

                        color: (root.currentFileName === fileName && !fileIsDir) ? "#1e3a5f" : (mouseArea.containsMouse ? "#16222a" : "transparent")
                        radius: 2

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 8

                            Text {
                                text: fileIsDir ? "[DIR]" : "[XML]"
                                color: fileIsDir ? "#f2994a" : "#00ffcc"
                                font.pixelSize: 10
                                font.bold: true
                                font.family: "Monospace"
                                Layout.preferredWidth: 40
                            }

                            Text {
                                text: fileName
                                color: fileIsDir ? "#ffffff" : "#c5c6c7"
                                font.pixelSize: 12
                                font.family: "Monospace"
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                        }

                        MouseArea {
                            id: mouseArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: {
                                if (!fileIsDir) {
                                    root.currentFileName = fileName;
                                }
                            }
                            onDoubleClicked: {
                                if (isDotDot) {
                                    folderModel.folder = folderModel.parentFolder;
                                } else if (fileIsDir) {
                                    // filePath liefert den absoluten Pfad des Ordners vom FolderListModel
                                    let targetPath = filePath.toString();
                                    if (!targetPath.startsWith("file://")) {
                                        targetPath = "file://" + targetPath;
                                    }
                                    folderModel.folder = targetPath;
                                } else {
                                    root.currentFileName = fileName;
                                    root.acceptSelection();
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // DATEINAME-EINGABE
            // ==========================================
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                Layout.bottomMargin: 5 // Abstand zur Buttonbar

                Text {
                    text: "File:"
                    color: "#00f0ff"
                    font.pixelSize: 12
                    font.bold: true
                    font.family: "Monospace"
                }

                TextField {
                    id: txtFileName
                    Layout.fillWidth: true
                    Layout.preferredHeight: 30
                    text: root.currentFileName
                    color: "#ffffff"
                    font.family: "Monospace"
                    background: Rectangle {
                        color: "#0c121d"
                        border.color: txtFileName.activeFocus ? "#00f0ff" : "#2f4268"
                        border.width: 1
                        radius: 2
                    }
                    onTextEdited: root.currentFileName = text
                }
            }
        }
    }

    // --- Logik beim Auswählen/Speichern (Einreihen in die Backend-Warteschlange) ---
    function acceptSelection() {
        if (root.currentFileName === "") return;

        let finalName = root.currentFileName;
        // Automatische Endung, falls im SaveMode vergessen
        if (root.isSaveMode && !finalName.toLowerCase().endsWith(".xml")) {
            finalName += ".xml";
        }

        let fullUrl = folderModel.folder + "/" + finalName;

        // Signal an die aufrufende Komponente (z.B. ButtonbarPanel) übergeben,
        // damit es direkt in die asynchrone Auftrags-Warteschlange des Backendsfließt
        root.accepted(fullUrl);
        root.close();
    }
}