import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import ResinTinker

// Slice mode side panel: the current resin profile. Edits apply to the session at once (marked fields,
// "modified"); Save / Save as… / Reset resolve them. Works without models on the plate.
Pane {
    id: root

    objectName: "slicePanel"
    padding: 8

    readonly property string separatorId: "__separator__"
    signal goToCheck(string id)

    function startExportAll(folder) {
        const existing = Slicing.exportAllConflicts(folder)
        if (existing.length > 0) {
            exportAllReplace.folder = folder
            exportAllReplace.names = existing
            exportAllReplace.open()
        } else {
            Slicing.exportAllPlates(folder)
        }
    }

    function openExportDialog() {
        exportFileDialog.selectedFile = "file:///" + Slicing.suggestedFileName
        exportFileDialog.open()
    }

    property string pendingSelection: ""
    property string message: ""
    property bool messageIsError: false
    property bool islandsExpanded: false // the island list under the islands check

    function showMessage(text, isError) {
        message = text
        messageIsError = isError
    }
    function requestSelect(id) {
        if (id === Resins.currentId)
            return
        if (Resins.modified) {
            pendingSelection = id
            switchDialog.open()
        } else {
            Resins.select(id)
        }
    }
    function isModified(key) { return Resins.modifiedFields.indexOf(key) >= 0 }
    // Untyped on purpose: Qt 6.8's qmlcachegen turns a typed binding with indexOf into C++ that narrows qsizetype.
    function isSupported(key) { return Printers.unsupported.indexOf(key) < 0 }
    // Lift and speed of the active plate when it has its own (add-multiple-plates).
    function isPlateField(key) { return Slicing.ownMotion && Slicing.motionKeys.indexOf(key) >= 0 }
    function valueOf(key) { return root.isPlateField(key) ? Slicing.motionValues[key] : Resins.values[key] }
    function isSet(key) { return root.valueOf(key) > 0 }

    // One numeric parameter: label, field (wheel/arrow stepping), unit, edited marker (click: reset), error.
    component ParamRow: ColumnLayout {
        id: row
        property string key
        property string label
        property string unit
        // "speed": shown in the Preferences speed unit (stored in mm/s).
        property string unitKind
        property int decimals: 2
        property real step: 0.1
        // Shown with its value but disabled when the current printer cannot use it.
        readonly property bool supported: root.isSupported(key)
        // Dimmed but editable while the value has no effect (e.g. Lift speed 2 without Lift height 2).
        property bool dimmed: false
        property string dimmedHint
        readonly property bool plateField: root.isPlateField(key)
        readonly property bool marked: plateField || root.isModified(key)
        Layout.fillWidth: true
        spacing: 1
        RowLayout {
            objectName: "row_" + row.key
            Layout.fillWidth: true
            HoverHandler { id: rowHover; enabled: !row.supported || row.dimmed }
            ToolTip.visible: rowHover.hovered && (!row.supported || row.dimmed)
            ToolTip.text: !row.supported ? Printers.unsupportedHint(row.key) : row.dimmed ? row.dimmedHint : ""
            ToolTip.delay: 300
            Rectangle {
                objectName: "marker_" + row.key
                implicitWidth: 4
                Layout.fillHeight: true
                radius: 2
                color: row.plateField ? "#ffb74d" : palette.highlight
                opacity: row.marked ? 1 : 0
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -3
                    enabled: row.marked
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: row.plateField ? Slicing.resetMotionField(row.key) : Resins.resetField(row.key)
                }
                ToolTip.visible: markerHover.hovered && row.marked
                ToolTip.text: row.plateField ? qsTr("This plate's value — click to take the resin's")
                                             : qsTr("Changed from the profile — click to reset")
                HoverHandler { id: markerHover }
            }
            Label {
                text: row.label
                Layout.fillWidth: true
                elide: Text.ElideRight
                font.bold: row.marked
                opacity: row.supported && !row.dimmed ? 1 : 0.45
            }
            NumberField {
                objectName: "param_" + row.key
                enabled: row.supported
                Layout.preferredWidth: 90
                decimals: row.decimals
                step: row.step
                unitKind: row.unitKind
                value: root.valueOf(row.key) === undefined ? 0 : root.valueOf(row.key)
                color: !row.plateField && Resins.fieldErrors[row.key] !== undefined ? "#ff8a80" : palette.text
                onCommitted: v => row.plateField ? Slicing.setMotionField(row.key, v) : Resins.setField(row.key, v)
            }
            Label { text: row.unitKind === "speed" ? Preferences.speedLabel : row.unit; opacity: 0.7; Layout.preferredWidth: 44 }
        }
        Label {
            Layout.fillWidth: true
            Layout.leftMargin: 10
            visible: Resins.fieldErrors[row.key] !== undefined
            text: Resins.fieldErrors[row.key] || ""
            color: "#ff8a80"
            font.pixelSize: 11
            wrapMode: Text.Wrap
        }
    }

    component TextParam: RowLayout {
        id: trow
        property string key
        property string label
        Layout.fillWidth: true
        Label { text: trow.label; Layout.preferredWidth: 70; font.bold: root.isModified(trow.key) }
        TextField {
            objectName: "param_" + trow.key
            Layout.fillWidth: true
            text: Resins.values[trow.key] || ""
            onEditingFinished: if (text !== (Resins.values[trow.key] || "")) Resins.setField(trow.key, text)
        }
    }

    Dialog {
        id: switchDialog
        objectName: "resinSwitchDialog"
        title: qsTr("Unsaved resin changes")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 320
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: qsTr("\"%1\" has unsaved changes. Keep them for later (they come back when you select this resin again), save them, or discard them?").arg(Resins.currentName)
        }
        footer: DialogButtonBox {
            Button { text: qsTr("Keep"); DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole }
            Button {
                text: qsTr("Save")
                enabled: !Resins.currentBuiltin
                DialogButtonBox.buttonRole: DialogButtonBox.ApplyRole
            }
            Button { text: qsTr("Discard"); DialogButtonBox.buttonRole: DialogButtonBox.DestructiveRole }
            Button { text: qsTr("Cancel"); DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
            onAccepted: { Resins.select(root.pendingSelection); switchDialog.close() }
            onApplied: {
                const r = Resins.save()
                if (r.ok)
                    Resins.select(root.pendingSelection)
                else
                    root.showMessage(r.error, true)
                switchDialog.close()
            }
            onDiscarded: { Resins.reset(); Resins.select(root.pendingSelection); switchDialog.close() }
            onRejected: switchDialog.close()
        }
    }
    Dialog {
        id: saveAsDialog
        objectName: "resinSaveAsDialog"
        title: qsTr("Save resin as")
        modal: true
        anchors.centerIn: Overlay.overlay
        width: 320
        standardButtons: Dialog.Ok | Dialog.Cancel
        onAboutToShow: { nameField.text = Resins.currentBuiltin ? qsTr("My resin") : Resins.currentName + qsTr(" copy"); nameField.selectAll(); nameField.forceActiveFocus() }
        TextField { id: nameField; width: parent.width; onAccepted: saveAsDialog.accept() }
        onAccepted: {
            const r = Resins.saveAs(nameField.text)
            root.showMessage(r.ok ? qsTr("Saved as \"%1\".").arg(Resins.currentName) : r.error, !r.ok)
        }
    }
    MessageDialog {
        id: deleteDialog
        title: qsTr("Delete resin profile")
        text: qsTr("Delete \"%1\"? The profile file is removed.").arg(Resins.currentName)
        buttons: MessageDialog.Yes | MessageDialog.No
        onButtonClicked: (button, role) => {
            if (button === MessageDialog.Yes) {
                const r = Resins.remove(Resins.currentId)
                root.showMessage(r.ok ? qsTr("Deleted.") : r.error, !r.ok)
            }
        }
    }
    MessageDialog { id: reportDialog; title: qsTr("PrusaSlicer import") }
    FileDialog {
        id: importDialog
        title: qsTr("Import PrusaSlicer resin (SLA material)")
        nameFilters: [qsTr("PrusaSlicer configuration (*.ini)"), qsTr("All files (*)")]
        fileMode: FileDialog.OpenFile
        onAccepted: {
            const r = Resins.importPrusa(selectedFile)
            root.showMessage(r.ok ? qsTr("Imported %n resin(s).", "", r.ids.length) : r.error, !r.ok)
            reportDialog.text = r.ok ? r.report : r.error
            reportDialog.open()
        }
    }
    FileDialog {
        id: exportDialog
        title: qsTr("Export as PrusaSlicer SLA material")
        nameFilters: [qsTr("PrusaSlicer configuration (*.ini)")]
        fileMode: FileDialog.SaveFile
        defaultSuffix: "ini"
        onAccepted: {
            const r = Resins.exportPrusa(selectedFile)
            root.showMessage(r.ok ? qsTr("Exported.") : r.error, !r.ok)
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        // --- Slicing (automatic in this mode): progress + Cancel, "Not sliced" + Slice after a cancel or a
        // failure, statistics, layer preview ---
        RowLayout {
            Layout.fillWidth: true
            Label {
                objectName: "notSliced"
                Layout.fillWidth: true
                visible: !Slicing.busy && Slicing.held
                text: qsTr("Not sliced")
                color: "#ffb74d"
            }
            Label {
                Layout.fillWidth: true
                visible: !Slicing.busy && !Slicing.held
                text: Scene.count === 0 ? qsTr("Add a model to slice.") : (Slicing.hasResult ? qsTr("Sliced") : "")
                opacity: 0.7
            }
            Label {
                Layout.fillWidth: true
                visible: Slicing.busy
                text: qsTr("Slicing… %1 %").arg(Math.round(Slicing.progress * 100))
            }
            Button {
                objectName: "sliceButton"
                visible: Slicing.busy || (Slicing.held && Scene.count > 0)
                highlighted: !Slicing.busy
                text: Slicing.busy ? qsTr("Cancel") : qsTr("Slice")
                onClicked: Slicing.busy ? Slicing.cancel() : Slicing.slice()
            }
            Button {
                objectName: "previewToggle"
                text: Slicing.previewActive ? qsTr("3D view") : qsTr("Layers")
                enabled: Slicing.hasResult
                checkable: true
                checked: Slicing.previewActive
                onToggled: Slicing.previewActive = checked
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Switch between the layer preview and the 3D view")
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: Slicing.hasResult
            Button {
                objectName: "exportButton"
                Layout.fillWidth: true
                text: Slicing.exporting ? qsTr("Cancel export") : qsTr("Export .%1…").arg(Slicing.outputExtension)
                enabled: Slicing.exporting || Slicing.exportBlocker === ""
                onClicked: {
                    if (Slicing.exporting) {
                        Slicing.cancelExport()
                    } else if (Slicing.exportWarnings.length > 0) {
                        exportConfirm.open()
                    } else {
                        root.openExportDialog()
                    }
                }
                ToolTip.visible: hovered && Slicing.exportBlocker !== ""
                ToolTip.text: Slicing.exportBlocker
            }
            Button {
                objectName: "openInUvtoolsButton"
                text: qsTr("UVtools ↗")
                enabled: !Slicing.exporting && Slicing.exportBlocker === ""
                onClicked: Slicing.openInUvtools()
                ToolTip.visible: hovered
                ToolTip.text: Slicing.exportBlocker !== ""
                              ? Slicing.exportBlocker
                              : qsTr("Open in UVtools: writes the sliced file (to a temporary folder unless it was just exported) and opens it there")
            }
            Label {
                objectName: "outputFormatLabel"
                visible: Slicing.outputFormatLabel !== ""
                text: Slicing.outputFormatLabel + (Slicing.outputExperimental ? " · " + qsTr("experimental") : "")
                color: Slicing.outputExperimental ? "#ffb74d" : palette.windowText
                opacity: Slicing.outputExperimental ? 1 : 0.7
                font.pixelSize: 11
                HoverHandler { id: formatHover }
                ToolTip.visible: formatHover.hovered
                ToolTip.text: Slicing.outputExperimental
                              ? qsTr("File format and version written. Experimental: checked against UVtools, not yet tested on the printer.")
                              : qsTr("File format and version written")
            }
        }
        // Export all plates (add-multiple-plates): a folder, one file per plate with models.
        Button {
            objectName: "exportAllButton"
            Layout.fillWidth: true
            visible: Scene.plateCount > 1
            text: qsTr("Export all plates…")
            enabled: !Slicing.exporting && !Slicing.exportingAll && Slicing.outputExtension !== ""
            onClicked: exportAllFolder.open()
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: qsTr("Slices every plate with models in turn and writes one .%1 file per plate into a folder").arg(Slicing.outputExtension)
        }
        FolderDialog {
            id: exportAllFolder
            objectName: "exportAllFolder"
            title: qsTr("Export all plates into")
            onAccepted: root.startExportAll(selectedFolder)
        }
        Dialog {
            id: exportAllReplace
            objectName: "exportAllReplace"
            property url folder
            property var names: []
            parent: Overlay.overlay
            anchors.centerIn: parent
            modal: true
            title: qsTr("Replace files?")
            width: Math.min(460, parent ? parent.width - 40 : 460)
            standardButtons: Dialog.Yes | Dialog.Cancel
            Label {
                width: parent.width
                text: qsTr("These files exist and will be replaced:") + "\n" + exportAllReplace.names.join("\n")
                wrapMode: Text.Wrap
            }
            onAccepted: Slicing.exportAllPlates(folder)
        }
        Popup {
            id: exportAllProgress
            objectName: "exportAllProgress"
            parent: Overlay.overlay
            anchors.centerIn: parent
            modal: true
            closePolicy: Popup.NoAutoClose
            visible: Slicing.exportingAll
            padding: 16
            ColumnLayout {
                spacing: 8
                Label { text: qsTr("Exporting all plates"); font.bold: true }
                Label { objectName: "exportAllText"; text: Slicing.exportAllText }
                ProgressBar {
                    Layout.preferredWidth: 320
                    value: Slicing.exporting ? Slicing.exportProgress : Slicing.progress
                }
                Button {
                    objectName: "exportAllCancel"
                    text: qsTr("Cancel")
                    Layout.alignment: Qt.AlignRight
                    onClicked: Slicing.cancelExportAll()
                }
            }
        }
        Dialog {
            id: exportAllReport
            objectName: "exportAllReport"
            parent: Overlay.overlay
            anchors.centerIn: parent
            modal: true
            title: qsTr("Export all plates")
            width: Math.min(520, parent ? parent.width - 40 : 520)
            standardButtons: Dialog.Ok
            ColumnLayout {
                width: parent.width
                spacing: 6
                Label { text: Slicing.exportMessage; font.bold: true; Layout.fillWidth: true; wrapMode: Text.Wrap }
                Repeater {
                    model: Slicing.exportAllReport
                    delegate: ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 1
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            text: modelData.skipped ? "–  " + modelData.plate + " — " + qsTr("skipped: no models")
                                  : (modelData.ok ? "✓  " : "✕  ") + modelData.plate + " — " +
                                    (modelData.ok ? qsTr("%1 (%2 MB)").arg(modelData.file).arg(modelData.sizeMb.toFixed(1))
                                                  : modelData.message)
                            color: modelData.ok ? palette.windowText : "#ff8a80"
                            opacity: modelData.skipped ? 0.6 : 1
                        }
                        Repeater {
                            model: modelData.warnings
                            delegate: Label {
                                required property string modelData
                                Layout.fillWidth: true
                                Layout.leftMargin: 18
                                text: "⚠  " + modelData
                                color: "#ffcc80"
                                wrapMode: Text.Wrap
                                font.pixelSize: 12
                            }
                        }
                    }
                }
            }
        }
        Connections {
            target: Slicing
            function onExportAllFinished(cancelled) { exportAllReport.open() }
        }
        ProgressBar {
            objectName: "exportProgress"
            Layout.fillWidth: true
            visible: Slicing.exporting
            value: Slicing.exportProgress
        }
        Label {
            objectName: "exportMessage"
            Layout.fillWidth: true
            visible: text !== "" && !Slicing.exporting
            text: Slicing.exportMessage !== "" ? Slicing.exportMessage
                  : (Slicing.hasResult && !Slicing.outdated && !Slicing.busy ? Slicing.exportBlocker : "")
            color: Slicing.exportError ? "#ff8a80" : palette.windowText
            opacity: Slicing.exportError ? 1 : 0.8
            wrapMode: Text.Wrap
            font.pixelSize: 12
        }
        Label {
            objectName: "uvtoolsReleasesLink"
            Layout.fillWidth: true
            visible: Slicing.uvtoolsMissing && !Slicing.exporting
            text: "<a href=\"https://github.com/sn4k3/UVtools/releases\">" + qsTr("Get UVtools") + "</a>"
            textFormat: Text.StyledText
            linkColor: "#80cbc4"
            font.pixelSize: 12
            onLinkActivated: link => Qt.openUrlExternally(link)
            HoverHandler { cursorShape: Qt.PointingHandCursor }
        }
        Dialog {
            id: exportConfirm
            objectName: "exportConfirm"
            parent: Overlay.overlay
            anchors.centerIn: parent
            modal: true
            title: qsTr("Export with warnings?")
            width: Math.min(460, parent ? parent.width - 40 : 460)
            ColumnLayout {
                anchors.fill: parent
                spacing: 6
                Repeater {
                    model: Slicing.exportWarnings
                    delegate: Label {
                        required property string modelData
                        Layout.fillWidth: true
                        text: "⚠  " + modelData
                        color: "#ffcc80"
                        wrapMode: Text.Wrap
                    }
                }
            }
            footer: DialogButtonBox {
                Button {
                    objectName: "exportAnyway"
                    text: qsTr("Export anyway")
                    DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                }
                Button {
                    objectName: "exportConfirmCancel"
                    text: qsTr("Cancel")
                    DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
                }
            }
            onAccepted: root.openExportDialog()
        }
        FileDialog {
            id: exportFileDialog
            objectName: "exportFileDialog"
            title: qsTr("Export for the printer")
            fileMode: FileDialog.SaveFile
            nameFilters: [qsTr("%1 files (*.%2)").arg(Slicing.outputExtension.toUpperCase()).arg(Slicing.outputExtension)]
            defaultSuffix: Slicing.outputExtension
            onAccepted: Slicing.exportFile(selectedFile)
        }
        ProgressBar {
            objectName: "sliceProgress"
            Layout.fillWidth: true
            visible: Slicing.busy
            value: Slicing.progress
        }
        Label {
            objectName: "outdatedNotice"
            Layout.fillWidth: true
            visible: Slicing.hasResult && Slicing.outdated && !Slicing.busy && Slicing.held
            text: qsTr("The models, printer or layer settings changed since this result.")
            color: "#ffb74d"
            wrapMode: Text.Wrap
            font.pixelSize: 12
        }
        Label {
            Layout.fillWidth: true
            visible: Slicing.message !== "" && !Slicing.busy
            text: Slicing.message
            opacity: 0.8
            wrapMode: Text.Wrap
            font.pixelSize: 12
        }
        GridLayout {
            objectName: "sliceStats"
            Layout.fillWidth: true
            visible: Slicing.hasResult
            columns: 2
            columnSpacing: 12
            rowSpacing: 2
            opacity: Slicing.outdated ? 0.55 : 1
            Label { text: qsTr("Print time"); opacity: 0.7 }
            Label { text: Slicing.stats.printTime || ""; font.bold: true }
            Label { text: qsTr("Layers"); opacity: 0.7 }
            Label { text: Preferences.lengthUnit < 0 ? "" : qsTr("%1 · %2").arg(Slicing.stats.layers || 0).arg(Preferences.formatLength(Number(Slicing.stats.heightMm || 0), 2)) }
            Label { text: qsTr("Resin"); opacity: 0.7 }
            Label { text: qsTr("%1 ml").arg(Number(Slicing.stats.volumeMl || 0).toFixed(2)) }
            Label { text: qsTr("Largest layer"); opacity: 0.7 }
            Label { text: Preferences.lengthUnit < 0 ? "" : Preferences.formatArea(Number(Slicing.stats.largestAreaMm2 || 0), 1) }
            Label { text: qsTr("Sliced in"); opacity: 0.7 }
            Label { text: qsTr("%1 s").arg(Number(Slicing.stats.sliceSeconds || 0).toFixed(2)); opacity: 0.7 }
        }
        // Checks before export: ✓ or ⚠ with a count; a click on a warning goes to where it is fixed.
        Label {
            text: qsTr("Checks")
            font.bold: true
            visible: Slicing.hasResult
            Layout.topMargin: 4
        }
        ColumnLayout {
            objectName: "checksList"
            Layout.fillWidth: true
            visible: Slicing.hasResult
            spacing: 0
            opacity: Slicing.outdated || Slicing.busy ? 0.55 : 1
            Repeater {
                model: Slicing.checks
                delegate: ColumnLayout {
                    id: checkRow
                    required property var modelData
                    readonly property bool islandRow: modelData.id === "islands" && !modelData.ok && modelData.known
                    Layout.fillWidth: true
                    spacing: 0
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        // The island list: a click on an island shows it in the Layers preview.
                        ToolButton {
                            objectName: checkRow.islandRow ? "islandsExpander" : ""
                            visible: checkRow.islandRow
                            text: root.islandsExpanded ? "▾" : "▸"
                            flat: true
                            padding: 0
                            implicitWidth: 20
                            implicitHeight: 20
                            onClicked: root.islandsExpanded = !root.islandsExpanded
                            ToolTip.visible: hovered
                            ToolTip.text: root.islandsExpanded ? qsTr("Hide the islands") : qsTr("List the islands")
                            ToolTip.delay: 500
                        }
                        ItemDelegate {
                            objectName: "check_" + checkRow.modelData.id
                            Layout.fillWidth: true
                            padding: 2
                            leftPadding: checkRow.islandRow ? 0 : 4
                            enabled: !checkRow.modelData.ok && checkRow.modelData.known
                            contentItem: Label {
                                text: (checkRow.modelData.ok ? "✓  " : checkRow.modelData.known ? "⚠  " : "…  ") + checkRow.modelData.text
                                color: checkRow.modelData.ok ? "#a5d6a7" : checkRow.modelData.known ? "#ffcc80" : palette.windowText
                                wrapMode: Text.Wrap
                                font.pixelSize: 12
                            }
                            onClicked: root.goToCheck(checkRow.modelData.id)
                            ToolTip.visible: hovered && enabled
                            ToolTip.text: qsTr("Show it")
                            ToolTip.delay: 500
                        }
                    }
                    ColumnLayout {
                        objectName: checkRow.islandRow ? "islandList" : ""
                        visible: checkRow.islandRow && root.islandsExpanded
                        Layout.fillWidth: true
                        Layout.leftMargin: 20
                        spacing: 0
                        RowLayout {
                            spacing: 2
                            ToolButton {
                                objectName: checkRow.islandRow ? "islandPrev" : ""
                                text: "◀"
                                padding: 0
                                implicitWidth: 24
                                implicitHeight: 22
                                onClicked: Slicing.stepIsland(-1)
                                ToolTip.visible: hovered
                                ToolTip.text: qsTr("Previous island  [")
                                ToolTip.delay: 500
                            }
                            ToolButton {
                                objectName: checkRow.islandRow ? "islandNext" : ""
                                text: "▶"
                                padding: 0
                                implicitWidth: 24
                                implicitHeight: 22
                                onClicked: Slicing.stepIsland(1)
                                ToolTip.visible: hovered
                                ToolTip.text: qsTr("Next island  ]")
                                ToolTip.delay: 500
                            }
                            Label {
                                text: Slicing.pickedIsland >= 0
                                      ? qsTr("%1 of %2").arg(Slicing.pickedIsland + 1).arg(Slicing.islandModel.count)
                                      : qsTr("%1 islands").arg(Slicing.islandModel.count)
                                font.pixelSize: 11
                                opacity: 0.7
                            }
                        }
                        ListView {
                            id: islandView
                            objectName: checkRow.islandRow ? "islandListView" : ""
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(count * 20, 180)
                            clip: true
                            model: Slicing.islandModel
                            currentIndex: Slicing.pickedIsland
                            onCurrentIndexChanged: if (currentIndex >= 0) positionViewAtIndex(currentIndex, ListView.Contain)
                            ScrollBar.vertical: ScrollBar { policy: islandView.contentHeight > islandView.height ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded }
                            delegate: ItemDelegate {
                                required property int index
                                required property int layerNo
                                required property real heightMm
                                required property real areaMm2
                                width: ListView.view.width
                                height: 20
                                padding: 1
                                leftPadding: 4
                                highlighted: index === Slicing.pickedIsland
                                contentItem: Label {
                                    text: Preferences.lengthUnit < 0 ? "" : qsTr("Layer %1 · %2 · %3").arg(layerNo + 1)
                                          .arg(Preferences.formatLength(heightMm, 2)).arg(Preferences.formatArea(areaMm2, 2))
                                    font.pixelSize: 11
                                    elide: Text.ElideRight
                                }
                                onClicked: Slicing.pickIsland(index)
                            }
                        }
                    }
                }
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: palette.mid; Layout.topMargin: 4; Layout.bottomMargin: 2 }

        Label { text: qsTr("Resin"); font.bold: true }
        RowLayout {
            Layout.fillWidth: true
            ComboBox {
                id: resinCombo
                objectName: "resinSelector"
                Layout.fillWidth: true
                textRole: "label"
                valueRole: "id"
                model: {
                    const list = Resins.profiles
                    const items = []
                    let separatorAdded = false
                    for (const p of list) {
                        if (!p.bestFor && !separatorAdded && items.length > 0) {
                            items.push({ id: root.separatorId, label: qsTr("— not tuned for this printer —") })
                            separatorAdded = true
                        }
                        items.push({ id: p.id, label: p.name })
                    }
                    return items
                }
                displayText: Resins.currentName + (Resins.modified ? qsTr("  (modified)") : "")
                currentIndex: Math.max(0, indexOfValue(Resins.currentId))
                delegate: ItemDelegate {
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    text: modelData.label
                    enabled: modelData.id !== root.separatorId
                    opacity: enabled ? 1 : 0.5
                    font.italic: !enabled
                    highlighted: resinCombo.highlightedIndex === index
                }
                onActivated: index => {
                    const id = valueAt(index)
                    currentIndex = Qt.binding(() => Math.max(0, indexOfValue(Resins.currentId)))
                    if (id !== root.separatorId)
                        root.requestSelect(id)
                }
                Connections {
                    target: Resins
                    function onProfilesChanged() { resinCombo.currentIndex = Qt.binding(() => Math.max(0, resinCombo.indexOfValue(Resins.currentId))) }
                    function onCurrentChanged() { resinCombo.currentIndex = Qt.binding(() => Math.max(0, resinCombo.indexOfValue(Resins.currentId))) }
                }
            }
            ToolButton {
                text: "⋯"
                onClicked: actionsMenu.open()
                Menu {
                    id: actionsMenu
                    y: parent.height
                    MenuItem { text: qsTr("Delete"); enabled: !Resins.currentBuiltin; onTriggered: deleteDialog.open() }
                    MenuSeparator {}
                    MenuItem { text: qsTr("Import PrusaSlicer…"); onTriggered: importDialog.open() }
                    MenuItem {
                        text: qsTr("Export PrusaSlicer…")
                        onTriggered: {
                            exportDialog.selectedFile = "file:///" + Resins.currentName.replace(/[\\/:*?"<>|@]/g, "_") + ".ini"
                            exportDialog.open()
                        }
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Button {
                objectName: "resinSave"
                text: qsTr("Save")
                Layout.fillWidth: true
                enabled: Resins.modified && !Resins.currentBuiltin
                ToolTip.visible: hovered && Resins.currentBuiltin
                ToolTip.text: qsTr("Built-in profiles are read-only: use Save as…")
                onClicked: {
                    const r = Resins.save()
                    root.showMessage(r.ok ? qsTr("Saved.") : r.error, !r.ok)
                }
            }
            Button { text: qsTr("Save as…"); Layout.fillWidth: true; onClicked: saveAsDialog.open() }
            Button {
                objectName: "resinReset"
                text: qsTr("Reset")
                Layout.fillWidth: true
                enabled: Resins.modified
                onClicked: Resins.reset()
            }
        }
        Rectangle {
            objectName: "notTunedHint"
            Layout.fillWidth: true
            visible: !Resins.tunedForPrinter
            implicitHeight: hintLabel.implicitHeight + 12
            radius: 4
            color: "#4a3b1f"
            border.color: "#a07a30"
            Label {
                id: hintLabel
                anchors.fill: parent
                anchors.margins: 6
                wrapMode: Text.Wrap
                text: qsTr("This resin is not tuned for %1. Check the exposure, or tick the printer under Best for.").arg(Printers.currentName)
            }
        }
        Label {
            Layout.fillWidth: true
            visible: root.message !== ""
            text: root.message
            color: root.messageIsError ? "#ff8a80" : palette.windowText
            wrapMode: Text.Wrap
            font.pixelSize: 12
        }

        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true

            ColumnLayout {
                width: scroll.availableWidth
                spacing: 10

                PanelSection {
                    title: qsTr("Layers")
                    Layout.fillWidth: true
                    ParamRow { key: "layerHeightMm"; label: qsTr("Layer height"); unit: qsTr("mm"); decimals: 3; step: 0.01 }
                    RowLayout {
                        Layout.fillWidth: true
                        Item { implicitWidth: 4 }
                        Label { text: qsTr("Anti-aliasing"); Layout.fillWidth: true; font.bold: root.isModified("antiAliasing") }
                        ComboBox {
                            objectName: "param_antiAliasing"
                            Layout.preferredWidth: 90
                            model: [1, 2, 4, 8]
                            displayText: "×" + currentText
                            currentIndex: Math.max(0, model.indexOf(Resins.values.antiAliasing))
                            onActivated: index => Resins.setField("antiAliasing", model[index])
                        }
                        Label { text: ""; Layout.preferredWidth: 36 }
                    }
                    ParamRow { key: "transitionLayers"; label: qsTr("Transition layers"); unit: ""; decimals: 0; step: 1 }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    CheckBox {
                        objectName: "ownMotion"
                        text: qsTr("Own lift and speed for this plate")
                        checked: Slicing.ownMotion
                        onToggled: Slicing.setOwnMotion(checked)
                        ToolTip.visible: hovered
                        ToolTip.delay: 500
                        ToolTip.text: qsTr("Lift and retract heights and speeds of this plate instead of the resin's; exposure stays the resin's")
                    }
                    Label {
                        visible: Slicing.ownMotion
                        Layout.fillWidth: true
                        Layout.leftMargin: 6
                        wrapMode: Text.Wrap
                        font.pixelSize: 11
                        opacity: 0.75
                        text: qsTr("Fields marked orange belong to %1 and are not saved into the resin.").arg(Scene.activePlateName)
                    }
                }
                PanelSection {
                    title: qsTr("Bottom layers")
                    Layout.fillWidth: true
                    ParamRow { key: "bottomLayers"; label: qsTr("Count"); unit: ""; decimals: 0; step: 1 }
                    ParamRow { key: "bottomExposureS"; label: qsTr("Exposure"); unit: qsTr("s"); decimals: 1; step: 1 }
                    ParamRow { key: "bottomLightOffS"; label: qsTr("Light-off delay"); unit: qsTr("s"); decimals: 1; step: 0.5 }
                    ParamRow { key: "bottomLiftHeightMm"; label: qsTr("Lift height"); unit: qsTr("mm"); decimals: 1; step: 0.5 }
                    ParamRow { key: "bottomLiftSpeedMmS"; label: qsTr("Lift speed"); unitKind: "speed"; decimals: 1; step: 0.1 }
                    ParamRow { key: "bottomLift2HeightMm"; label: qsTr("Lift height 2"); unit: qsTr("mm"); decimals: 1; step: 0.5 }
                    ParamRow {
                        key: "bottomLift2SpeedMmS"; label: qsTr("Lift speed 2"); unitKind: "speed"; decimals: 1; step: 0.1
                        dimmed: !root.isSet("bottomLift2HeightMm")
                        dimmedHint: qsTr("Used when Lift height 2 is set")
                    }
                    ParamRow { key: "bottomRetractSpeedMmS"; label: qsTr("Retract speed"); unitKind: "speed"; decimals: 1; step: 0.1 }
                    ParamRow { key: "bottomRetract2HeightMm"; label: qsTr("Retract height 2"); unit: qsTr("mm"); decimals: 1; step: 0.5 }
                    ParamRow { key: "bottomRetract2SpeedMmS"; label: qsTr("Retract speed 2"); unitKind: "speed"; decimals: 1; step: 0.1 }
                }
                PanelSection {
                    title: qsTr("Normal layers")
                    Layout.fillWidth: true
                    ParamRow { key: "normalExposureS"; label: qsTr("Exposure"); unit: qsTr("s"); decimals: 2; step: 0.1 }
                    ParamRow { key: "normalLightOffS"; label: qsTr("Light-off delay"); unit: qsTr("s"); decimals: 1; step: 0.5 }
                    ParamRow { key: "normalLiftHeightMm"; label: qsTr("Lift height"); unit: qsTr("mm"); decimals: 1; step: 0.5 }
                    ParamRow { key: "normalLiftSpeedMmS"; label: qsTr("Lift speed"); unitKind: "speed"; decimals: 1; step: 0.1 }
                    ParamRow { key: "normalLift2HeightMm"; label: qsTr("Lift height 2"); unit: qsTr("mm"); decimals: 1; step: 0.5 }
                    ParamRow {
                        key: "normalLift2SpeedMmS"; label: qsTr("Lift speed 2"); unitKind: "speed"; decimals: 1; step: 0.1
                        dimmed: !root.isSet("normalLift2HeightMm")
                        dimmedHint: qsTr("Used when Lift height 2 is set")
                    }
                    ParamRow { key: "retractSpeedMmS"; label: qsTr("Retract speed"); unitKind: "speed"; decimals: 1; step: 0.1 }
                    ParamRow { key: "normalRetract2HeightMm"; label: qsTr("Retract height 2"); unit: qsTr("mm"); decimals: 1; step: 0.5 }
                    ParamRow { key: "retract2SpeedMmS"; label: qsTr("Retract speed 2"); unitKind: "speed"; decimals: 1; step: 0.1 }
                }
                PanelSection {
                    title: qsTr("Size compensation")
                    Layout.fillWidth: true
                    ParamRow { key: "xyCompensationMm"; label: qsTr("XY compensation"); unit: qsTr("mm"); decimals: 2; step: 0.01 }
                    ParamRow { key: "elephantFootMm"; label: qsTr("Elephant foot"); unit: qsTr("mm"); decimals: 2; step: 0.01 }
                }
                PanelSection {
                    title: qsTr("Best for")
                    Layout.fillWidth: true
                    Repeater {
                        objectName: "bestForList"
                        model: {
                            const names = Printers.profiles.map(p => p.name)
                            const best = Resins.values.bestFor || []
                            for (const b of best) {
                                if (names.findIndex(n => n.toLowerCase() === b.toLowerCase()) < 0)
                                    names.push(b)
                            }
                            return names
                        }
                        CheckBox {
                            id: bestForBox
                            required property string modelData
                            // Fill the panel instead of widening it: long printer names elide (full name on hover).
                            Layout.fillWidth: true
                            Layout.preferredWidth: 0
                            text: modelData
                            ToolTip.visible: hovered && contentItem.truncated === true
                            ToolTip.text: modelData
                            checked: (Resins.values.bestFor || []).some(b => b.toLowerCase() === modelData.toLowerCase())
                            onToggled: {
                                let list = (Resins.values.bestFor || []).filter(b => b.toLowerCase() !== modelData.toLowerCase())
                                if (checked)
                                    list.push(modelData)
                                Resins.setField("bestFor", list)
                            }
                        }
                    }
                }
                PanelSection {
                    title: qsTr("Info")
                    Layout.fillWidth: true
                    expanded: false
                    TextParam { key: "vendor"; label: qsTr("Vendor") }
                    TextParam { key: "materialType"; label: qsTr("Type") }
                    TextParam { key: "colour"; label: qsTr("Colour") }
                    TextArea {
                        objectName: "param_notes"
                        Layout.fillWidth: true
                        Layout.preferredHeight: 70
                        placeholderText: qsTr("Notes")
                        wrapMode: TextEdit.Wrap
                        text: Resins.values.notes || ""
                        onEditingFinished: if (text !== (Resins.values.notes || "")) Resins.setField("notes", text)
                    }
                }
            }
        }
    }
}
