import QtQuick
import QtQuick.Controls

MenuItem {
    id: me
    property string glyph
    property string keys
    property bool danger: false
    implicitHeight: visible ? 34 : 0; height: implicitHeight
    readonly property real need: leftPadding + rightPadding + 38 + name.implicitWidth + (keys ? 28 + k.implicitWidth : 0) + 14   // so that no name is cut
    implicitWidth: need
    opacity: enabled ? 1 : 0.35
    background: Rectangle { x: 6; width: me.width - 12; height: me.height; radius: win.r(10); color: me.highlighted && me.enabled ? win.over : "transparent" }
    indicator: null; arrow: null
    contentItem: Item {
        Glyph { id: g; x: 10; anchors.verticalCenter: parent.verticalCenter; name: me.checked ? "check" : me.glyph; ink: me.danger ? win.red : win.ink; side: 17 }
        Label { id: name; anchors { left: parent.left; leftMargin: 38; right: k.left; verticalCenter: parent.verticalCenter } horizontalAlignment: Text.AlignLeft; text: me.text; elide: Text.ElideRight; color: me.danger ? win.red : win.ink }
        Label { id: k; anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter } text: me.keys; color: win.dim; font.pixelSize: win.px(12) }
    }
}
