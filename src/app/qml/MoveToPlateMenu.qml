import QtQuick
import QtQuick.Controls
import ResinTinker

// "Move to plate" submenu (add-multiple-plates): every other plate and New plate. Moves the selected models,
// or the model at `row` of the active plate when it is not selected (row −1: the selection).
Menu {
    id: menu
    property int row: -1
    title: qsTr("Move to plate")

    Instantiator {
        model: Scene.plates
        delegate: MenuItem {
            required property int index
            required property string name
            required property bool active
            objectName: "moveTo_" + index
            text: name
            visible: !active
            height: visible ? implicitHeight : 0
            onTriggered: Scene.moveToPlate(menu.row, index)
        }
        onObjectAdded: (index, object) => menu.insertItem(index, object)
        onObjectRemoved: (index, object) => menu.removeItem(object)
    }
    MenuSeparator {}
    MenuItem {
        objectName: "moveToNewPlate"
        text: qsTr("New plate")
        onTriggered: Scene.moveToPlate(menu.row, -1)
    }
}
