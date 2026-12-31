import QtQuick
import QtQuick.Controls

AbstractButton {
    id: me
    checkable: true; implicitWidth: 46; implicitHeight: 28; opacity: enabled ? 1 : 0.4
    background: Rectangle { radius: 14; color: me.checked ? win.accent : win.soft; border.width: me.activeFocus ? 2 : 1; border.color: me.activeFocus ? win.ink : me.checked ? win.accent : win.line }
    contentItem: Item { Rectangle { width: 20; height: 20; radius: 10; anchors.verticalCenter: parent.verticalCenter; x: me.checked ? parent.width - 24 : 4; color: me.checked ? win.overAccent : win.dim; Behavior on x { NumberAnimation { duration: 110 } } } }
}
