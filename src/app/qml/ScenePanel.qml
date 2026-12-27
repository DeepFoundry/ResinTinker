import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import ResinTinker

// Left panel (all modes): the View block (display categories, view commands, SpaceMouse status) and the
// Plates block (the plate with its models). Both blocks collapse; the state persists.
Pane {
    id: root

    property var viewport
    property Action fitAction
    property Action resetAction

    objectName: "scenePanel"
    padding: 8

    // Name field shown in place of a label while renaming: Enter or leaving it applies, Escape cancels.
    component RenameField: TextField {
        id: field
        property bool active: false
        property string initial
        signal apply(string text)
        property bool cancelled: false
        visible: active
        selectByMouse: true
        onActiveChanged: if (active) {
            cancelled = false
            text = initial
            selectAll()
            forceActiveFocus()
        }
        function finish() {
            if (!active)
                return
            if (!cancelled && text.trim().length > 0 && text.trim() !== initial)
                apply(text.trim())
            list.editing = ""
            list.forceActiveFocus()
        }
        onAccepted: finish()
        onActiveFocusChanged: if (!activeFocus) finish()
        Keys.onEscapePressed: {
            cancelled = true
            finish()
        }
    }

    component ModelRow: ItemDelegate {
        id: row
        required property int index
        required property string name
        required property bool outOfVolume
        required property bool selected
        required property var triangles
        required property bool missing
        required property bool changed
        required property bool embedded
        required property bool linked
        required property int supportCount
        required property bool supportsChanged
        required property bool hollowed
        required property bool hidden
        required property var objectId

        objectName: "modelRow"
        Layout.fillWidth: true
        Layout.leftMargin: 16
        highlighted: selected
        padding: 4
        leftPadding: 6
        ToolTip.visible: hovered && nameLabel.truncated
        ToolTip.text: name
        ToolTip.delay: 600

        contentItem: RowLayout {
            spacing: 4
            Label {
                text: "⚠"
                color: row.missing || row.changed ? "#ffcc80" : "#ff8a80"
                visible: row.outOfVolume || row.missing || row.changed
                ToolTip.visible: warnHover.hovered
                ToolTip.text: row.missing ? qsTr("File not found — right-click to locate it")
                            : row.changed ? qsTr("The file changed since the project was saved")
                            : qsTr("Outside the build volume")
                HoverHandler { id: warnHover }
            }
            Label {
                id: nameLabel
                visible: list.editing !== "m" + row.index
                text: row.name
                elide: Text.ElideMiddle
                Layout.fillWidth: true
                font.bold: row.selected
                font.italic: row.missing
                font.strikeout: row.hidden
                opacity: row.missing || row.hidden ? 0.5 : 1
            }
            RenameField {
                objectName: "modelRename"
                active: list.editing === "m" + row.index
                initial: row.name
                Layout.fillWidth: true
                onApply: text => Scene.renameModel(row.index, text)
            }
            Label {
                objectName: "hollowMark"
                text: "◌"
                visible: row.hollowed
                opacity: 0.7
                ToolTip.visible: hollowHover.hovered
                ToolTip.text: qsTr("Hollowed")
                HoverHandler { id: hollowHover }
            }
            Label {
                objectName: "supportsMark"
                text: row.supportsChanged ? "⟂⚠" : "⟂"
                visible: row.supportCount > 0
                color: row.supportsChanged ? "#ffcc80" : palette.text
                opacity: row.supportsChanged ? 1 : 0.6
                ToolTip.visible: supHover.hovered
                ToolTip.text: row.supportsChanged
                              ? qsTr("%n support(s); tilted or scaled after the supports were placed", "",
                                     row.supportCount)
                              : qsTr("%n support(s)", "", row.supportCount)
                HoverHandler { id: supHover }
            }
            Label {
                text: "📦"
                visible: row.embedded
                font.pixelSize: 11
                ToolTip.visible: embHover.hovered
                ToolTip.text: qsTr("Embedded in the project file")
                HoverHandler { id: embHover }
            }
            ToolButton {
                objectName: "hideButton"
                text: "👁"
                font.pixelSize: 12 // an emoji fallback font would make the row taller
                font.strikeout: row.hidden
                opacity: row.hidden ? 0.4 : 0.8
                enabled: !row.missing
                implicitWidth: 28
                implicitHeight: 24
                ToolTip.visible: hovered
                ToolTip.text: row.hidden ? qsTr("Show (hidden models are not drawn or sliced)")
                                         : qsTr("Hide: not drawn or sliced, e.g. to reprint part of the plate")
                onClicked: Scene.setObjectHidden(row.objectId, !row.hidden)
            }
            ToolButton {
                text: "✕"
                implicitWidth: 28
                implicitHeight: 24
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Delete")
                onClicked: Scene.removeAt(row.index)
            }
        }

        onClicked: {
            list.forceActiveFocus()
            if (!missing)
                Scene.selectRow(index, Qt.application.keyboardModifiers)
        }
        onDoubleClicked: list.editing = "m" + index
        // Drag to another plate's row (add-multiple-plates): moves the selection when the row is selected, else
        // only this model, as Move to plate does.
        DragHandler {
            id: rowDrag
            objectName: "modelRowDrag"
            target: null
            // The plate tree's Flickable must not take the drag over.
            grabPermissions: PointerHandler.CanTakeOverFromAnything
            enabled: !row.missing && list.editing === ""
            onActiveChanged: {
                if (active) {
                    dragProxy.begin(row.index, row.selected ? Scene.selectionCount : 1, row.name)
                    dragProxy.follow(row.mapToItem(dragProxy.parent, centroid.position))
                } else {
                    dragProxy.end()
                }
            }
            onCentroidChanged: if (active) dragProxy.follow(row.mapToItem(dragProxy.parent, centroid.position))
        }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: {
                if (!row.missing && !row.selected)
                    Scene.selectRow(row.index, 0)
                rowMenu.popup()
            }
        }
        Menu {
            id: rowMenu
            MenuItem {
                text: qsTr("Locate file…")
                visible: row.missing
                height: visible ? implicitHeight : 0
                onTriggered: {
                    locateDialog.row = row.index
                    locateDialog.open()
                }
            }
            MenuItem {
                text: qsTr("Rename")
                onTriggered: list.editing = "m" + row.index
            }
            MoveToPlateMenu {
                objectName: "rowMoveMenu"
                row: row.index
                enabled: !row.missing
            }
            MenuItem {
                objectName: "embedMenuItem"
                text: qsTr("Embed in project")
                visible: !row.missing && !row.embedded
                height: visible ? implicitHeight : 0
                onTriggered: Project.setEmbedded(row.index, true)
            }
            MenuItem {
                text: qsTr("Link to file")
                visible: !row.missing && row.embedded && row.linked
                height: visible ? implicitHeight : 0
                onTriggered: Project.setEmbedded(row.index, false)
            }
            MenuItem {
                text: qsTr("Delete")
                onTriggered: Scene.removeAt(row.index)
            }
        }
    }


    // What a dragged model row shows under the cursor. The drop targets are the other plates' rows and +
    // (items with a dropPlate property ≥ −1), found under the cursor on every move.
    Rectangle {
        id: dragProxy
        objectName: "modelDragProxy"
        property int row: -1          // a model row of the active plate, or
        property var objectId: 0      // a model of an inactive plate
        property int sourcePlate: -1  // the plate it comes from: no drop there
        property int count: 0
        property string label
        property Item target: null
        property point last
        readonly property bool dragging: sourcePlate >= 0
        z: 100
        visible: dragging
        width: proxyLabel.implicitWidth + 16
        height: proxyLabel.implicitHeight + 8
        radius: 4
        color: palette.highlight
        opacity: 0.9
        Label {
            id: proxyLabel
            anchors.centerIn: parent
            color: palette.highlightedText
            text: dragProxy.count > 1 ? qsTr("%n model(s)", "", dragProxy.count) : dragProxy.label
        }
        function begin(r, n, name) {
            row = r
            objectId = 0
            count = n
            label = name
            sourcePlate = Scene.activePlate
        }
        function beginObject(id, plate, name) {
            row = -1
            objectId = id
            count = 1
            label = name
            sourcePlate = plate
        }
        // Scrolls the plate tree while the cursor is near its top or bottom edge.
        Timer {
            id: edgeScroll
            property real speed: 0 // px per tick, negative: up
            interval: 16
            repeat: true
            running: dragProxy.dragging && speed !== 0
            onTriggered: {
                const f = tree.contentItem
                const maxY = Math.max(0, f.contentHeight - f.height)
                const y = Math.max(0, Math.min(maxY, f.contentY + speed))
                if (y === f.contentY)
                    return
                f.contentY = y
                dragProxy.target = dragProxy.dropTargetAt(blocks, dragProxy.last)
            }
        }
        function dropTargetAt(item, p) {
            if (!item.visible)
                return null
            const local = item.mapFromItem(dragProxy.parent, p)
            if (local.x < 0 || local.y < 0 || local.x > item.width || local.y > item.height)
                return null
            if (item.dropPlate !== undefined && item.dropPlate >= -1 && item.dropPlate !== sourcePlate)
                return item
            if (item.dropPlate !== undefined)
                return null
            for (let i = item.children.length - 1; i >= 0; --i) {
                const hit = dropTargetAt(item.children[i], p)
                if (hit)
                    return hit
            }
            return null
        }
        function follow(p) {
            last = p
            x = p.x + 8
            y = p.y + 8
            target = dragging ? dropTargetAt(blocks, p) : null
            // Edge scrolling: up to 12 px per frame within 32 px of the tree's top or bottom.
            const t = tree.mapFromItem(dragProxy.parent, p)
            const zone = 32
            const inside = tree.visible && t.x >= 0 && t.x <= tree.width
            edgeScroll.speed = !inside ? 0
                             : t.y < zone ? -12 * Math.min(1, (zone - t.y) / zone)
                             : t.y > tree.height - zone ? 12 * Math.min(1, (t.y - tree.height + zone) / zone)
                             : 0
        }
        function end() {
            // The move rebuilds the model rows, the dragged one included: run it after the drag has finished.
            if (target) {
                const r = row
                const id = objectId
                const plate = target.dropPlate
                Qt.callLater(() => r >= 0 ? Scene.moveToPlate(r, plate) : Scene.moveObjectToPlate(id, plate))
            }
            edgeScroll.speed = 0
            target = null
            row = -1
            objectId = 0
            sourcePlate = -1
        }
    }

    ColumnLayout {
        id: blocks
        anchors.fill: parent
        spacing: 6

        PanelSection {
            id: viewSection
            objectName: "viewBlock"
            Layout.fillWidth: true
            title: qsTr("View")
            expanded: !Preferences.viewCollapsed
            onExpandedChanged: Preferences.viewCollapsed = !expanded
            ViewBlock {
                Layout.fillWidth: true
            }
        }

        PanelSection {
            objectName: "cameraBlock"
            Layout.fillWidth: true
            title: qsTr("Camera")
            CameraBlock {
                Layout.fillWidth: true
                viewport: root.viewport
                fitAction: root.fitAction
                resetAction: root.resetAction
            }
        }

        ToolButton {
            id: platesHeader
            objectName: "platesBlock"
            readonly property bool expanded: !Preferences.platesCollapsed
            Layout.fillWidth: true
            text: (expanded ? "▾  " : "▸  ") + qsTr("Plates")
            font.bold: true
            contentItem: Label {
                text: parent.text
                font: parent.font
                horizontalAlignment: Text.AlignLeft
                verticalAlignment: Text.AlignVCenter
            }
            onClicked: Preferences.platesCollapsed = expanded
        }

        // Plate tree (add-multiple-plates): a row per plate, its models below. A click on a plate row makes it
        // active; double-click or F2 renames plates and models in place.
        ScrollView {
            id: tree
            objectName: "plateTree"
            visible: platesHeader.expanded
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            // Rows never widen the panel: long names elide (otherwise switching plates shifts the rows sideways).
            contentWidth: availableWidth
            implicitWidth: 0

            // Keyboard focus for the model rows (Delete, Escape, F2).
            FocusScope {
                id: list
                objectName: "modelList"
                width: tree.availableWidth
                implicitHeight: plates.implicitHeight
                focus: true
                // The row being renamed: "p<index>" for a plate, "m<row>" for a model of the active plate,
                // "o<objectId>" for a model of another plate.
                property string editing: ""

                Keys.onDeletePressed: Scene.removeSelected()
                Keys.onEscapePressed: Scene.clearSelection()
                Keys.onPressed: event => {
                    if (event.key === Qt.Key_F2) {
                        list.renameCurrent()
                        event.accepted = true
                    }
                }
                function renameCurrent() {
                    if (Scene.selectionCount === 1) {
                        for (let r = 0; r < Scene.count; ++r) {
                            if (Scene.isRowSelected(r)) {
                                list.editing = "m" + r
                                return
                            }
                        }
                    }
                    list.editing = "p" + Scene.activePlate
                }

                ColumnLayout {
                    id: plates
                    width: parent.width
                    spacing: 0

                    Repeater {
                        model: Scene.plates
                        delegate: ColumnLayout {
                            id: plateItem
                            required property int index
                            required property string name
                            required property int modelCount
                            required property bool active
                            required property var plateModels
                            Layout.fillWidth: true
                            spacing: 0

                            ItemDelegate {
                                id: plateRow
                                objectName: "plateRow" + (plateItem.index === 0 ? "" : "_" + plateItem.index)
                                Layout.fillWidth: true
                                highlighted: plateItem.active && Scene.plateCount > 1
                                padding: 4
                                leftPadding: 4
                                contentItem: RowLayout {
                                    spacing: 6
                                    Label {
                                        objectName: "plateActiveMark"
                                        text: plateItem.active ? "●" : "○"
                                        color: plateItem.active ? palette.highlight : palette.text
                                        opacity: plateItem.active ? 1 : 0.5
                                    }
                                    Label {
                                        objectName: "plateName"
                                        visible: list.editing !== "p" + plateItem.index
                                        text: plateItem.name
                                        font.bold: true
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    RenameField {
                                        objectName: "plateRename"
                                        active: list.editing === "p" + plateItem.index
                                        initial: plateItem.name
                                        Layout.fillWidth: true
                                        onApply: text => Scene.renamePlate(plateItem.index, text)
                                    }
                                    Label {
                                        text: plateItem.modelCount > 0 ? qsTr("%n model(s)", "", plateItem.modelCount) : ""
                                        opacity: 0.6
                                    }
                                }
                                onClicked: {
                                    list.forceActiveFocus()
                                    Scene.setActivePlate(plateItem.index)
                                }
                                onDoubleClicked: list.editing = "p" + plateItem.index
                                // Drop target of a dragged model row (dragProxy finds it by this property).
                                readonly property int dropPlate: plateItem.index
                                Rectangle {
                                    anchors.fill: parent
                                    visible: dragProxy.target === parent
                                    color: Qt.alpha(palette.highlight, 0.3)
                                    border.width: 1
                                    border.color: palette.highlight
                                    radius: 2
                                }
                            }

                            // The active plate's models.
                            Repeater {
                                model: plateItem.active ? Scene.models : null
                                delegate: ModelRow {}
                            }
                            // Another plate's models: a click shows that plate with the model selected.
                            Repeater {
                                model: plateItem.active ? [] : plateItem.plateModels
                                delegate: ItemDelegate {
                                    id: otherRow
                                    required property var modelData
                                    objectName: "otherModelRow"
                                    Layout.fillWidth: true
                                    Layout.leftMargin: 16
                                    padding: 3
                                    leftPadding: 6
                                    opacity: 0.75
                                    contentItem: RowLayout {
                                        spacing: 4
                                        Label {
                                            text: "⚠"
                                            visible: otherRow.modelData.outOfVolume || otherRow.modelData.missing
                                            color: otherRow.modelData.missing ? "#ffcc80" : "#ff8a80"
                                        }
                                        Label {
                                            visible: list.editing !== "o" + otherRow.modelData.objectId
                                            text: otherRow.modelData.name
                                            elide: Text.ElideMiddle
                                            font.italic: otherRow.modelData.missing
                                            font.strikeout: otherRow.modelData.hidden
                                            opacity: otherRow.modelData.hidden ? 0.5 : 1
                                            Layout.fillWidth: true
                                        }
                                        RenameField {
                                            active: list.editing === "o" + otherRow.modelData.objectId
                                            initial: otherRow.modelData.name
                                            Layout.fillWidth: true
                                            onApply: text => Scene.renameObject(otherRow.modelData.objectId, text)
                                        }
                                        Label {
                                            text: "⟂"
                                            visible: otherRow.modelData.supportCount > 0
                                            opacity: 0.6
                                        }
                                        ToolButton {
                                            objectName: "otherHideButton"
                                            text: "👁"
                                            font.pixelSize: 12
                                            font.strikeout: otherRow.modelData.hidden
                                            opacity: otherRow.modelData.hidden ? 0.4 : 0.8
                                            enabled: !otherRow.modelData.missing
                                            implicitWidth: 28
                                            implicitHeight: 20
                                            ToolTip.visible: hovered
                                            ToolTip.text: otherRow.modelData.hidden ? qsTr("Show") : qsTr("Hide")
                                            onClicked: Scene.setObjectHidden(otherRow.modelData.objectId,
                                                                             !otherRow.modelData.hidden)
                                        }
                                    }
                                    DragHandler {
                                        objectName: "otherRowDrag"
                                        target: null
                                        grabPermissions: PointerHandler.CanTakeOverFromAnything
                                        enabled: !otherRow.modelData.missing && list.editing === ""
                                        onActiveChanged: {
                                            if (active) {
                                                dragProxy.beginObject(otherRow.modelData.objectId, plateItem.index,
                                                                      otherRow.modelData.name)
                                                dragProxy.follow(otherRow.mapToItem(dragProxy.parent, centroid.position))
                                            } else {
                                                dragProxy.end()
                                            }
                                        }
                                        onCentroidChanged: if (active)
                                            dragProxy.follow(otherRow.mapToItem(dragProxy.parent, centroid.position))
                                    }
                                    onClicked: if (!modelData.missing) Scene.showObject(modelData.objectId)
                                    onDoubleClicked: if (!modelData.missing) list.editing = "o" + modelData.objectId
                                }
                            }
                            Label {
                                objectName: "emptyPlateHint"
                                visible: plateItem.active && Scene.count === 0
                                Layout.fillWidth: true
                                Layout.leftMargin: 16
                                Layout.topMargin: 4
                                Layout.bottomMargin: 6
                                text: qsTr("No models yet.\nOpen (Ctrl+O) or drop STL files here.")
                                wrapMode: Text.WordWrap
                                opacity: 0.55
                            }
                        }
                    }
                }
            }
        }

        FileDialog {
            id: locateDialog
            property int row: -1
            title: qsTr("Locate model file")
            nameFilters: [qsTr("STL files (*.stl *.STL)"), qsTr("All files (*)")]
            onAccepted: Project.locate(row, selectedFile)
        }

        Item { // keeps the blocks at the top when Plates is collapsed
            visible: !platesHeader.expanded
            Layout.fillHeight: true
        }

        RowLayout {
            visible: platesHeader.expanded
            Layout.fillWidth: true
            Layout.leftMargin: 8
            spacing: 4
            Button {
                objectName: "addPlate"
                text: "+"
                implicitWidth: 34
                ToolTip.visible: hovered
                ToolTip.delay: 400
                ToolTip.text: qsTr("Add a plate (drop models here to move them to a new plate)")
                onClicked: Scene.addPlate()
                readonly property int dropPlate: -1 // a dragged model row dropped here goes to a new plate
                Rectangle {
                    anchors.fill: parent
                    visible: dragProxy.target === parent
                    color: Qt.alpha(palette.highlight, 0.3)
                    border.width: 1
                    border.color: palette.highlight
                    radius: 2
                }
            }
            Button {
                objectName: "removePlate"
                text: "−"
                implicitWidth: 34
                enabled: Scene.plateCount > 1
                ToolTip.visible: hovered
                ToolTip.delay: 400
                ToolTip.text: qsTr("Delete this plate")
                onClicked: Scene.count > 0 ? removePlateDialog.open() : Scene.removePlate(Scene.activePlate)
            }
            Button {
                objectName: "clearPlate"
                text: qsTr("Clear plate")
                Layout.fillWidth: true
                enabled: Scene.count > 0
                onClicked: Scene.clear()
            }
        }

        Dialog {
            id: removePlateDialog
            objectName: "removePlateDialog"
            parent: Overlay.overlay
            anchors.centerIn: parent
            modal: true
            title: qsTr("Delete plate")
            width: 380
            standardButtons: Dialog.Ok | Dialog.Cancel
            Label {
                width: parent.width
                text: qsTr("Delete %1 with its %n model(s)?", "", Scene.count).arg(Scene.activePlateName)
                wrapMode: Text.Wrap
            }
            onAccepted: Scene.removePlate(Scene.activePlate)
        }
    }
}
