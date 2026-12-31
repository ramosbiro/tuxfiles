import QtQuick
import QtQuick.Controls

/** A sheet with a title, what is chosen now, and what changes it. */
Rectangle {
    id: me
    property string title
    property string now
    property string back          // the word that gives it back to how it came
    property string note
    default property alias inside: body.data
    signal undone()
    width: parent ? parent.width : 0; height: col.height + 26
    radius: win.r(16); color: win.card; border.width: 1; border.color: win.mix(win.card, win.ink, 0.07)
    opacity: enabled ? 1 : 0.5
    Column {
        id: col
        x: 14; y: 12; width: parent.width - 28; spacing: 10
        Item {
            visible: me.title; width: parent.width; height: Math.max(name.height, 30)
            Label { id: name; anchors.verticalCenter: parent.verticalCenter; width: parent.width - value.width - (reset.visible ? reset.width + 10 : 0) - 10; horizontalAlignment: Text.AlignLeft; text: me.title; color: win.ink; font.pixelSize: win.px(15); font.weight: Font.DemiBold; wrapMode: Text.Wrap }
            Label { id: value; anchors { right: reset.visible ? reset.left : parent.right; rightMargin: reset.visible ? 10 : 0; verticalCenter: parent.verticalCenter } text: me.now; color: win.dim }
            Press { id: reset; visible: me.back; anchors { right: parent.right; verticalCenter: parent.verticalCenter } text: me.back; implicitHeight: 30; implicitWidth: contentItem.children[0].implicitWidth + 22; onClicked: me.undone() }
        }
        Column { id: body; width: parent.width; spacing: 10 }
        Label { visible: me.note; width: parent.width; horizontalAlignment: Text.AlignLeft; text: me.note; color: win.dim; font.pixelSize: win.px(12); wrapMode: Text.Wrap }
    }
}
