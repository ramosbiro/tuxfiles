import QtQuick
import QtQuick.Controls

/** A button with a border, or full of colour. */
AbstractButton {
    id: me
    property string glyph
    property bool main: false
    implicitHeight: 38; implicitWidth: row.implicitWidth + 32; hoverEnabled: true; opacity: enabled ? 1 : 0.4
    background: Rectangle { radius: win.r(11); color: me.main ? win.accent : me.down ? win.press : me.hovered ? win.over : "transparent"; border.width: me.main && !me.activeFocus ? 0 : 1; border.color: me.activeFocus ? win.ink : me.hovered ? win.accent : win.edgeLine; opacity: me.main && me.hovered ? 0.88 : 1 }
    contentItem: Item { Row { id: row; anchors.centerIn: parent; spacing: 8; Glyph { visible: name; name: me.glyph; ink: me.main ? win.overAccent : win.ink; anchors.verticalCenter: parent.verticalCenter } Label { text: me.text; color: me.main ? win.overAccent : win.ink; anchors.verticalCenter: parent.verticalCenter } } }
}
