import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import ResinTinker

// Camera block of the common panel: view commands, the SpaceMouse status and switches for camera control by the
// mouse and by the SpaceMouse (see openspec "view-panel").
ColumnLayout {
    id: root

    property var viewport // ViewportItem (SpaceMouse status)
    property Action fitAction
    property Action resetAction

    spacing: 4

    RowLayout {
        Layout.fillWidth: true
        spacing: 4
        Button {
            Layout.fillWidth: true
            action: root.fitAction
            text: qsTr("Fit")
        }
        Button {
            Layout.fillWidth: true
            action: root.resetAction
            text: qsTr("Reset view")
        }
    }

    CheckBox {
        objectName: "mouseCamera"
        text: qsTr("Mouse")
        checked: Preferences.mouseCamera
        onToggled: Preferences.mouseCamera = checked
        Layout.fillWidth: true
        ToolTip.visible: hovered
        ToolTip.delay: 500
        ToolTip.text: qsTr("Turn and pan the view with mouse drags, set the orbit center with a double-click. Off: clicks only (the wheel still zooms), e.g. to place supports while flying with the SpaceMouse.")
    }
    RowLayout {
        Layout.fillWidth: true
        spacing: 4
        CheckBox {
            objectName: "spaceMouseCamera"
            text: qsTr("SpaceMouse")
            checked: Preferences.spaceMouseCamera
            onToggled: Preferences.spaceMouseCamera = checked
            ToolTip.visible: hovered
            ToolTip.delay: 500
            ToolTip.text: qsTr("Move the view with the SpaceMouse (and its Fit / Reset buttons)")
        }
        Item { Layout.fillWidth: true }
        Label {
            objectName: "spaceMouseStatus"
            readonly property bool connected: root.viewport ? root.viewport.spaceMouseConnected : false
            text: connected ? qsTr("● connected") : qsTr("○ not connected")
            opacity: connected ? 0.9 : 0.45
            ToolTip.visible: smHover.hovered
            ToolTip.text: connected ? qsTr("Connected via spacenavd") : qsTr("No SpaceMouse (spacenavd not running)")
            HoverHandler { id: smHover }
        }
    }
}
