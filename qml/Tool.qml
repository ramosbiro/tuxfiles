import QtQuick
import QtQuick.Controls

AbstractButton {
    id: me
    property string glyph
    property string hint: text
    property bool lit: false
    property bool small: false
    implicitWidth: row.implicitWidth + (text && !small ? 24 : 18); implicitHeight: 36
    opacity: enabled ? 1 : 0.35
    focusPolicy: Qt.NoFocus
    hoverEnabled: true
    Accessible.name: hint
    ToolTip {
        visible: me.hovered && !me.down && me.hint && (me.small || !me.text); delay: 700; text: me.hint; y: me.height + 6
        padding: 8; leftPadding: 12; rightPadding: 12
        background: Rectangle { radius: win.r(10); color: win.panel; border.width: win.rim; border.color: win.line }
        contentItem: Label { text: me.hint; color: win.ink; font.pixelSize: win.px(12) }
    }
    background: Rectangle { radius: win.r(11); color: me.lit ? win.soft : me.down ? win.press : me.hovered ? win.over : "transparent"; border.width: me.lit ? 1 : 0; border.color: win.line }
    contentItem: Item {
        Row {
            id: row
            anchors.centerIn: parent; spacing: 8
            Glyph { name: me.glyph; visible: name; anchors.verticalCenter: parent.verticalCenter }
            Label { text: me.text; visible: text && !me.small; color: win.ink; anchors.verticalCenter: parent.verticalCenter }
        }
    }
}
