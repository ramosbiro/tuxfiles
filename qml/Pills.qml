import QtQuick
import QtQuick.Controls

/** One of a few: [[value, text], ...]. */
Flow {
    id: me
    property var options: []
    property var value
    signal picked(var value)
    spacing: 6; opacity: enabled ? 1 : 0.4
    Repeater {
        model: me.options
        AbstractButton {
            id: one
            required property var modelData
            readonly property bool on: me.value === modelData[0]
            text: modelData[1]; hoverEnabled: true; implicitHeight: 34; implicitWidth: words.implicitWidth + 28
            background: Rectangle { radius: win.r(12); color: one.on ? win.chosen : one.hovered ? win.over : "transparent"; border.width: 1; border.color: one.on ? win.accent : one.activeFocus ? win.ink : win.line }
            contentItem: Label { id: words; text: one.text; color: win.ink; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
            onClicked: me.picked(modelData[0])
        }
    }
}
