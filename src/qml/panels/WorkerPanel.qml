import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import "../dialogs"
import "../themes"
import "../controls"

Rectangle {
    id: pnlWorker
    Layout.fillWidth: true
    Layout.fillHeight: true
    radius: uiRadius

    // Prüfen, ob der Serien-Modus aktiv ist (operationMode === 1)
    property bool isSeriesMode: (backend && backend.operationMode === 1)

    gradient: Gradient {
        GradientStop { position: 0.0; color: "#161c2b" }
        GradientStop { position: 1.0; color: "#090c12" }
    }

    // Äußerer Cyberpunk-Rahmen
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#2f4268" }
    Rectangle { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right; anchors.margins: 1; height: 1; color: "#04060a" }
    Rectangle { anchors.top: parent.top; anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#2f4268" }
    Rectangle { anchors.top: parent.top; anchors.right: parent.right; anchors.bottom: parent.bottom; anchors.margins: 1; width: 1; color: "#04060a" }

    Connections {
        target: backend

        function onRequestTreeSelection(titleIndex, pgcIndex, angleIndex) {
            if (backend && backend.strukturmanager && backend.strukturmanager.treeManager) {
                backend.strukturmanager.treeManager.selectNodeByIndices(titleIndex, pgcIndex, angleIndex);
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 0

        // --- UNSER ZENTRALES TRON TAB CONTROL ---
        TronTabControl {
            id: workerTabControl
            Layout.fillWidth: true
            Layout.fillHeight: true

            // Alle Tabs in korrekter Reihenfolge
            tabTitles: [
                qsTr("Metadaten"),
                isSeriesMode ? qsTr("Struktur & Episoden") : qsTr("Struktur & Kapitel"),
                qsTr("Streams & Filter"),
                qsTr("Streams & Codec"),
                qsTr("Batch Verarbeitung")
            ]

            // ==========================================
            // TAB 1: METADATEN (TRANSPARENTE QUELLEN)
            // ==========================================
            ColumnLayout {
                anchors.fill: parent
                spacing: 6

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    color: "#0c121d"
                    border.color: "#2f4268"
                    border.width: 1
                    radius: 2

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        // --- STAFFEL COMBOBOX (Hart auf kompakte Breite limitiert) ---
                        RowLayout {
                            visible: isSeriesMode
                            spacing: 4
                            Layout.maximumWidth: 100 // Limitiert die gesamte Gruppe

                            Text {
                                text: qsTr("Staffel:")
                                color: colNeonCyan
                                font.pixelSize: 12
                                font.bold: true
                            }

                            TronComboBox {
                                id: cbSeason
                                Layout.preferredWidth: 45  // Kompakt für 1-3 Ziffern
                                Layout.maximumWidth: 45
                                Layout.preferredHeight: 26

                                model: (backend && backend.metadataManager && backend.metadataManager.seasonsModel) ? backend.metadataManager.seasonsModel : ["1", "2", "3", "4", "5"]

                                editText: (backend && backend.mediaJobManager) ? backend.mediaJobManager.targetSeason.toString() : "1"

                                onEditTextChanged: {
                                    var val = parseInt(editText);
                                    if (!isNaN(val) && backend && backend.mediaJobManager) {
                                        backend.mediaJobManager.targetSeason = val;
                                    }
                                }

                                onActivated: (index) => {
                                                 var val = parseInt(currentText);
                                                 if (!isNaN(val) && backend && backend.mediaJobManager) {
                                                     backend.mediaJobManager.targetSeason = val;
                                                 }
                                             }
                            }
                        }

                        Text {
                            text: qsTr("Titel:")
                            color: colNeonCyan
                            font.pixelSize: 12
                            font.bold: true
                        }

                        // --- TITEL COMBOBOX (Nimmt nun den gesamten restlichen Platz ein) ---
                        TronComboBox {
                            id: cbTitle
                            Layout.fillWidth: true
                            Layout.preferredHeight: 26

                            model: (backend && backend.metadataManager) ? backend.metadataManager.getMetadataCandidates() : []
                            textRole: "label"

                            Connections {
                                target: backend && backend.metadataManager ? backend.metadataManager : null
                                function onMetadataCandidatesChanged() {
                                    cbTitle.model = (backend && backend.metadataManager) ? backend.metadataManager.getMetadataCandidates() : [];
                                }
                            }

                            Connections {
                                target: backend
                                function onSuggestTitle(title) {
                                    if (cbTitle.editText.trim() === "" && title) {
                                        cbTitle.editText = title;
                                    }
                                }
                            }

                            onActivated: (index) => {
                                             if (backend && backend.metadataManager) {
                                                 backend.metadataManager.selectMetadataCandidate(index);
                                                 backend.metadataManager.selectProvider(index + 1);

                                                 var selectedItem = cbTitle.model[index];
                                                 if (selectedItem && selectedItem.title) {
                                                     cbTitle.editText = selectedItem.title;
                                                 }
                                             }
                                         }

                            onAccepted: {
                                let manualTitle = editText.trim();
                                if (manualTitle !== "" && backend && backend.metadataManager) {
                                    backend.metadataManager.retryMetadataSearch(manualTitle, backend.operationMode === 1);
                                }
                            }
                        }

                        Button {
                            id: btnSearchManual
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 26
                            enabled: cbTitle.editText.trim().length > 0

                            contentItem: Text {
                                text: "🔍"
                                font.pixelSize: 14
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                opacity: btnSearchManual.enabled ? 1.0 : 0.3
                            }

                            background: Rectangle {
                                color: btnSearchManual.pressed ? "#00ffff" : (btnSearchManual.hovered ? "#1a2a3a" : "#111119")
                                border.color: btnSearchManual.enabled ? colNeonCyan : "#333344"
                                border.width: 1
                                radius: uiRadius
                            }

                            onClicked: {
                                let manualTitle = cbTitle.editText.trim();
                                if (manualTitle !== "" && backend && backend.metadataManager) {
                                    backend.metadataManager.retryMetadataSearch(manualTitle, backend.operationMode === 1);
                                }
                            }
                        }
                    }
                }

                SplitView {
                    id: splitViewMetadata
                    orientation: Qt.Horizontal
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.4
                        SplitView.minimumWidth: 180
                        SplitView.fillHeight: true
                        color: "transparent"

                        TronListView {
                            anchors.fill: parent
                            headerText: "Verfügbare Metadaten-Quellen"
                            model: (backend && backend.metadataManager) ? backend.metadataManager.metadataProvidersModel : null
                            displayRole: "label"
                            enabledRole: "hasResults"

                            onItemClicked: (index, modelData) => {
                                               if (backend && backend.metadataManager) {
                                                   backend.metadataManager.selectProvider(index);
                                               }
                                           }
                        }
                    }

                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.6
                        SplitView.minimumWidth: 220
                        SplitView.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 6

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 120
                                color: "#0c121d"
                                border.color: "#2f4268"
                                border.width: 1
                                radius: 2
                                visible: backend && backend.metadataManager && backend.metadataManager.activeMetadataDetails["coverData"] !== undefined

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 8
                                    spacing: 12

                                    Image {
                                        id: coverPreview
                                        Layout.preferredWidth: 70
                                        Layout.preferredHeight: 100
                                        fillMode: Image.PreserveAspectFit
                                        source: {
                                            var details = backend ? backend.metadataManager.activeMetadataDetails : null;
                                            if (details && details["coverData"] && details["coverData"].length > 0) {
                                                return "data:image/jpeg;base64," + Qt.btoa(details["coverData"]);
                                            }
                                            return "";
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 4

                                        Text {
                                            text: "Cover Vorschau"
                                            color: colNeonCyan
                                            font.pixelSize: 11
                                            font.bold: true
                                        }

                                        Text {
                                            text: "Das Filmcover wurde erfolgreich als Binärdatei geladen und steht für den Export/PhotoProvider bereit."
                                            color: "#8fa3bf"
                                            font.pixelSize: 10
                                            Layout.fillWidth: true
                                            wrapMode: Text.WordWrap
                                        }
                                    }
                                }
                            }

                            TronListView {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                headerText: "Quellen-Details & Bearbeitung"

                                columns: [
                                    { role: "fieldName", width: 140, color: colNeonCyan, bold: true },
                                    { role: "fieldValue", editable: true, multiLine: false }
                                ]

                                model: {
                                    if (!backend || !backend.metadataManager) return [];
                                    var detailsMap = backend.metadataManager.activeMetadataDetails;
                                    var list = [];
                                    var isEditable = detailsMap["editable"] === true;
                                    for (var key in detailsMap) {
                                        if (key !== "editable" && key !== "coverData") {
                                            list.push({
                                                          "fieldName": key,
                                                          "fieldValue": detailsMap[key],
                                                          "editable": isEditable
                                                      });
                                        }
                                    }
                                    return list;
                                }

                                onFieldEdited: (index, fieldKey, newValue) => {
                                                   if (backend && backend.metadataManager) {
                                                       backend.metadataManager.updateAggregatorField(fieldKey, newValue);
                                                   }
                                               }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 2: STRUKTUR & KAPITEL / EPISODEN
            // ==========================================
            ColumnLayout {
                anchors.fill: parent
                spacing: 6

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    color: "#0c121d"
                    border.color: "#2f4268"
                    border.width: 1
                    radius: 2

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        // 1. ADD-BUTTON GANZ LINKS
                        Button {
                            text: qsTr("Add")
                            Layout.preferredHeight: 24
                            Layout.preferredWidth: 80
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#162032"
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colNeonCyan
                                font.pixelSize: 11
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend) {
                                    backend.addCurrentSelectionToProject();
                                }
                                if (typeof ripDialog !== 'undefined' && ripDialog.open) {
                                    ripDialog.open();
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }

                        // 2. NEUER MANUELLER ÜBERNEHMEN-BUTTON GANZ RECHTS
                        Button {
                            text: qsTr("Metadaten & Episoden übernehmen")
                            Layout.preferredHeight: 24
                            enabled: (backend && backend.mediaJobManager) ? backend.mediaJobManager.canApplyManualAssignment : false

                            background: Rectangle {
                                color: parent.enabled ? (parent.hovered ? "#1e3a5f" : "#162032") : "#0c0f16"
                                border.color: parent.enabled ? colNeonCyan : "#333344"
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: parent.enabled ? colNeonCyan : "#555566"
                                font.pixelSize: 11
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.applyManualEpisodeSelection();
                                }
                            }
                        }
                    }
                }

                SplitView {
                    id: splitViewInput
                    orientation: Qt.Horizontal
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    TronTreeView {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 200
                        SplitView.fillHeight: true

                        headerText: isSeriesMode ? "Series Structure (Discs / Episodes selection)" : "Title -> Program Chain -> Angle"
                        showCheckBoxes: isSeriesMode
                        model: (backend && backend.strukturmanager) ? backend.strukturmanager.treeManager : null
                    }

                    TronTreeView {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 150
                        SplitView.fillHeight: true

                        headerText: isSeriesMode ? "Discs & Formatted Episodes" : "Chapters"
                        showCheckBoxes: isSeriesMode
                        allowEditing: true
                        showEpisodeDetails: true // Aktiviert Laufzeitspalte und Vorschaubutton
                        model: (backend && backend.strukturmanager) ? backend.strukturmanager.episodeTreeManager : null

                        onPreviewClicked: (discNumber, episodeNumber) => {
                            if (backend && backend.mediaJobManager) {
                                var info = backend.mediaJobManager.getPreviewInfo(discNumber, episodeNumber);
                                if (info.path !== "") {
                                    console.log("[UI] Starte Vorschau für Transportstrom:", info.path, "Frames:", info.startFrame, "-", info.endFrame);
                                    // Hier bindest du deinen Videoplayer / das Videofenster an
                                } else {
                                    console.log("[UI] Kein exportierter Transportstrom (TS) für diese Episode verfügbar.");
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 3: STREAMS & FILTER
            // ==========================================
            ColumnLayout {
                anchors.fill: parent
                spacing: 6

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    color: "#0c121d"
                    border.color: "#2f4268"
                    border.width: 1
                    radius: 2

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        FilterChooseDialog {
                            id: filterDialog
                        }

                        Item { Layout.fillWidth: true }

                        Button {
                            text: "+"
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 24

                            background: Rectangle {
                                color: parent.hovered ? "#162032" : "#0c121d"
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colNeonCyan
                                font.pixelSize: 12
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }

                            onClicked: {
                                if (backend) {
                                    backend.prepareFilterOptionsForActiveStream();
                                }
                                filterDialog.open();
                            }
                        }

                        Button {
                            text: "-"
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 24

                            background: Rectangle {
                                color: parent.hovered ? "#162032" : "#0c121d"
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colNeonCyan
                                font.pixelSize: 12
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }

                            onClicked: {
                                if (backend) {
                                    backend.removeSelectedFilter();
                                }
                            }
                        }
                    }
                }

                SplitView {
                    id: streamsFilterSplitView
                    orientation: Qt.Horizontal
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 200
                        SplitView.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 4

                            Text {
                                text: "Streams"
                                color: colNeonCyan
                                font.pixelSize: 11
                                font.bold: true
                            }

                            ListView {
                                id: lvStreams
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 2
                                model: backend ? backend.streamModel : []

                                delegate: Rectangle {
                                    width: lvStreams.width
                                    height: 28
                                    color: model.isSelected ? "#1e3a5f" : (mouseAreaStream.containsMouse ? "#162032" : "#0c121d")
                                    radius: 2

                                    MouseArea {
                                        id: mouseAreaStream
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        onClicked: {
                                            if (backend) {
                                                backend.selectStreamForFilters(index);
                                            }
                                        }
                                    }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 6
                                        anchors.rightMargin: 6
                                        spacing: 6

                                        CheckBox {
                                            checked: isChecked
                                            Layout.preferredWidth: 20
                                            onToggled: isChecked = checked
                                        }

                                        Text {
                                            text: "[" + streamType + "]"
                                            color: streamType === "VIDEO" ? "#2f80ed" : (streamType === "AUDIO" ? "#f2994a" : "#27ae60")
                                            font.pixelSize: 10
                                            font.bold: true
                                            Layout.preferredWidth: 45
                                        }

                                        Text {
                                            text: streamId
                                            color: colTextLight
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 35
                                        }

                                        Text {
                                            text: langName
                                            color: colTextLight
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 70
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            text: details1
                                            color: "#8fa3bf"
                                            font.pixelSize: 11
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }

                                        Text {
                                            text: details2
                                            color: "#8fa3bf"
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 55
                                        }

                                        Text {
                                            text: details3
                                            color: "#8fa3bf"
                                            font.pixelSize: 11
                                            Layout.preferredWidth: 45
                                        }
                                    }
                                }
                            }
                        }
                    }

                    Rectangle {
                        SplitView.preferredWidth: parent.width * 0.5
                        SplitView.minimumWidth: 200
                        SplitView.fillHeight: true
                        color: "transparent"

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 4
                            spacing: 4

                            Text {
                                text: "Filter"
                                color: colNeonCyan
                                font.pixelSize: 11
                                font.bold: true
                            }

                            ListView {
                                id: lvFilters
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                spacing: 2
                                model: (backend && backend.filterManager) ? backend.filterManager.activeFilterModel : null

                                delegate: Rectangle {
                                    width: lvFilters.width
                                    height: 36
                                    color: "#0c121d"
                                    border.color: "#2f4268"
                                    border.width: 1
                                    radius: 2

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.margins: 6

                                        Text {
                                            text: model.filterName
                                            color: "#ffffff"
                                            font.pixelSize: 11
                                            font.bold: true
                                            Layout.preferredWidth: 100
                                        }

                                        Text {
                                            text: model.filterConfigSummary
                                            color: "#9aa0a6"
                                            font.pixelSize: 10
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 4: STREAMS & CODEC
            // ==========================================
            ColumnLayout {
                anchors.fill: parent
                spacing: 6

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    color: "#0c121d"
                    border.color: "#2f4268"
                    border.width: 1
                    radius: 2

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        Text {
                            text: "Ausgewählte Streams & Codec-Konfiguration"
                            color: colNeonCyan
                            font.pixelSize: 11
                            font.bold: true
                        }

                        Item { Layout.fillWidth: true }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "transparent"

                    CodecChooseDialog {
                        id: codecDialog
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 4

                        ListView {
                            id: lvStreamsCodec
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 2
                            model: backend ? backend.streamModel : []

                            delegate: Rectangle {
                                visible: model.isChecked !== undefined ? model.isChecked : false
                                implicitWidth: lvStreamsCodec.width
                                implicitHeight: visible ? 28 : 0
                                color: mouseAreaCodec.containsMouse ? "#162032" : "#0c121d"
                                radius: 2

                                property int streamIndex: index

                                MouseArea {
                                    id: mouseAreaCodec
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    hoverEnabled: true
                                    onClicked: (mouse) => {
                                                   if (backend) {
                                                       backend.selectStreamForCodec(streamIndex);
                                                   }
                                                   if (mouse.button === Qt.RightButton) {
                                                       codecContextMenu.popup();
                                                   }
                                               }
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 6
                                    anchors.rightMargin: 6
                                    spacing: 6

                                    Text {
                                        text: "[" + streamType + "]"
                                        color: streamType === "VIDEO" ? "#2f80ed" : (streamType === "AUDIO" ? "#f2994a" : "#27ae60")
                                        font.pixelSize: 10
                                        font.bold: true
                                        Layout.preferredWidth: 45
                                    }

                                    Text {
                                        text: streamId
                                        color: colTextLight
                                        font.pixelSize: 11
                                        Layout.preferredWidth: 35
                                    }

                                    Text {
                                        text: langName
                                        color: colTextLight
                                        font.pixelSize: 11
                                        Layout.preferredWidth: 70
                                        elide: Text.ElideRight
                                    }

                                    Text {
                                        text: model.codecSummary || "Kein Codec gewählt"
                                        color: model.codecSummary ? "#00ffcc" : "#556677"
                                        font.pixelSize: 11
                                        font.bold: !!model.codecSummary
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                }

                                Menu {
                                    id: codecContextMenu

                                    topPadding: 3
                                    bottomPadding: 3
                                    leftPadding: 2
                                    rightPadding: 2

                                    background: Rectangle {
                                        implicitWidth: 135
                                        color: "#0c121d"
                                        border.color: "#2f4268"
                                        border.width: 1
                                        radius: 3
                                    }

                                    MenuItem {
                                        id: item1
                                        implicitHeight: 24
                                        width: codecContextMenu.width - 4

                                        contentItem: Text {
                                            text: "Codec wählen"
                                            color: item1.highlighted ? "#ffffff" : colNeonCyan
                                            font.pixelSize: 11
                                            font.family: "Monospace"
                                            verticalAlignment: Text.AlignVCenter
                                            leftPadding: 10
                                            rightPadding: 10
                                        }

                                        background: Rectangle {
                                            anchors.fill: parent
                                            anchors.margins: 2
                                            color: item1.highlighted ? "#1e3a5f" : "transparent"
                                            radius: 2
                                        }

                                        onTriggered: {
                                            if (backend) {
                                                backend.selectStreamForCodec(streamIndex);
                                                backend.prepareCodecOptionsForActiveStream();
                                            }
                                            codecDialog.open();
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // ==========================================
            // TAB 5: BATCH VERARBEITUNG
            // ==========================================
            ColumnLayout {
                anchors.fill: parent
                spacing: 6

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 38
                    color: "#0c121d"
                    border.color: "#2f4268"
                    border.width: 1
                    radius: 2

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 8

                        Text {
                            text: "Media Job Queue"
                            color: colNeonCyan
                            font.pixelSize: 11
                            font.bold: true
                        }

                        Item { Layout.fillWidth: true }

                        Button {
                            text: "Start Queue"
                            Layout.preferredHeight: 24
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#0c121d"
                                border.color: colNeonCyan
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colNeonCyan
                                font.pixelSize: 11
                                font.bold: true
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.startQueue();
                                }
                            }
                        }

                        Button {
                            text: "Pause"
                            Layout.preferredHeight: 24
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#0c121d"
                                border.color: "#2f4268"
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colTextLight
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.pauseQueue();
                                }
                            }
                        }

                        Button {
                            text: "Clear Finished"
                            Layout.preferredHeight: 24
                            background: Rectangle {
                                color: parent.hovered ? "#1e3a5f" : "#0c121d"
                                border.color: "#2f4268"
                                border.width: 1
                                radius: 2
                            }
                            contentItem: Text {
                                text: parent.text
                                color: colTextLight
                                font.pixelSize: 11
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: {
                                if (backend && backend.mediaJobManager) {
                                    backend.mediaJobManager.clearFinishedJobs();
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "transparent"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 4
                        spacing: 6

                        ListView {
                            id: lvBatchJobs
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 2
                            model: (backend && backend.mediaJobManager) ? backend.mediaJobManager.jobModel : null

                            delegate: Rectangle {
                                width: lvBatchJobs.width
                                height: 32
                                color: "#0c121d"
                                border.color: "#2f4268"
                                border.width: 1
                                radius: 2

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.margins: 6
                                    spacing: 8

                                    Text {
                                        text: "[" + (model.jobStatus || "IDLE") + "]"
                                        color: model.jobStatus === "RUNNING" ? "#f2994a" : (model.jobStatus === "FINISHED" ? "#27ae60" : "#8fa3bf")
                                        font.pixelSize: 10
                                        font.bold: true
                                        Layout.preferredWidth: 65
                                    }

                                    Text {
                                        text: model.jobTitle || "Job"
                                        color: "#ffffff"
                                        font.pixelSize: 11
                                        Layout.preferredWidth: 120
                                        elide: Text.ElideRight
                                    }

                                    ProgressBar {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 8
                                        from: 0
                                        to: 100
                                        value: model.jobProgress || 0
                                    }

                                    Text {
                                        text: (model.jobProgress || 0) + "%"
                                        color: colTextLight
                                        font.pixelSize: 10
                                        Layout.preferredWidth: 35
                                        horizontalAlignment: Text.AlignRight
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