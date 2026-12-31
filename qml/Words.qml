import QtQuick
import QtQuick.Controls

/** One of a few: [[value, text, drawing], ...]. With drawings they stand side by side, each one with its own. */
Flow {
    id: me
    property var options: []
    property var value
    property bool big: options.length > 0 && options[0].length > 2
    signal picked(var value)
    spacing: 8; width: parent ? parent.width : 0
    Repeater {
        model: me.options
        AbstractButton {
            id: one
            required property var modelData
            readonly property bool on: me.value === modelData[0]
            readonly property string drawing: modelData[2] || ""
            text: modelData[1]; hoverEnabled: true; Accessible.checked: on
            width: me.big ? (me.width - 8 * (me.options.length - 1)) / me.options.length : Math.min(me.width, words.implicitWidth + (dot.visible ? 23 : 0) + 24); height: me.big ? 88 : 36
            background: Rectangle { radius: win.r(11); color: one.down ? win.press : "transparent"; border.width: one.on ? 2 : 1; border.color: one.on || one.hovered || one.activeFocus ? win.accent : win.edgeLine }
            contentItem: Item {
                Image { visible: one.drawing.startsWith("image:"); anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 8 } width: 48; height: 48; sourceSize: Qt.size(96, 96); source: visible ? one.drawing : "" }
                Glyph { visible: one.drawing && !one.drawing.startsWith("image:"); anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 16 } side: 32; name: visible ? one.drawing : "" }
                Rectangle { id: dot; visible: !me.big && one.modelData[0] === "auto"; x: 12; anchors.verticalCenter: parent.verticalCenter; width: 16; height: 16; radius: 6; color: win.main }
                Label { id: words; anchors { bottom: me.big ? parent.bottom : undefined; bottomMargin: 8; verticalCenter: me.big ? undefined : parent.verticalCenter } x: me.big ? 4 : dot.visible ? 35 : 12; width: me.big ? parent.width - 8 : one.width - x - 12; horizontalAlignment: me.big ? Text.AlignHCenter : Text.AlignLeft; elide: Text.ElideRight; text: one.text; color: win.ink; font.pixelSize: win.px(14) }
            }
            onClicked: me.picked(modelData[0])
        }
    }
}
