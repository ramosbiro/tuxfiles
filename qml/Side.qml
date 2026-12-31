import QtQuick
import QtQuick.Controls

Flickable {
    id: me
    property string here
    signal go(string path)
    signal goNew(string path)
    contentHeight: all.height + 20; clip: true
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    component Line: AbstractButton {
        id: l
        property string glyph
        property string path
        property bool leaves: false
        property real used: -1
        signal leave()
        width: all.width; implicitHeight: 34; hoverEnabled: true; focusPolicy: Qt.NoFocus
        background: Rectangle { radius: win.r(11); color: on.containsDrag ? win.chosen : me.here && me.here === l.path ? win.soft : l.hovered ? win.over : "transparent"; border.width: me.here && me.here === l.path ? 1 : 0; border.color: win.line }
        contentItem: Item {
            Glyph { x: 6; anchors.verticalCenter: parent.verticalCenter; name: l.glyph }
            Label { anchors { left: parent.left; leftMargin: 34; right: parent.right; rightMargin: l.leaves ? 34 : 6; verticalCenter: parent.verticalCenter } horizontalAlignment: Text.AlignLeft; text: l.text; elide: Text.ElideRight; color: win.ink }
        }
        Tool { visible: l.leaves; anchors { right: parent.right; verticalCenter: parent.verticalCenter } glyph: "player-eject"; hint: win.t("eject"); implicitHeight: 30; onClicked: l.leave() }
        TapHandler { acceptedButtons: Qt.MiddleButton; onTapped: me.goNew(l.path) }
        Landing { id: on; anchors.fill: parent; to: l.path === "computer:" ? "" : l.path }
        onClicked: if (path) me.go(path)
    }
    component Head: Label { leftPadding: 8; topPadding: 14; bottomPadding: 4; color: win.dim; font.pixelSize: win.px(12) }

    Column {
        id: all
        x: 10; y: 10; width: me.width - 20; spacing: 2
        Repeater {
            model: app.folders
            Line { required property var modelData; text: win.name(modelData.name); glyph: modelData.glyph; path: modelData.path }
        }
        Line { text: win.t("trash"); glyph: "trash"; path: "trash:" }
        Head { text: win.t("devices") }
        Line { text: win.t("computer"); glyph: "device-desktop"; path: "computer:" }
        Repeater {
            model: places.list.filter(p => p.kind !== "network" && (p.out || p.kind === "disc"))   // the other ones are in the computer
            Line {
                required property var modelData
                text: win.partName(modelData); glyph: win.diskGlyph(modelData.kind); path: modelData.path
                leaves: modelData.path !== "" && !modelData.system && modelData.out
                onLeave: places.unmount(modelData.id)
                onClicked: if (!path) win.enter(modelData)
            }
        }
        Head { text: win.t("network") }
        Repeater {
            id: net
            model: places.list.filter(p => p.kind === "network")
            Line { required property var modelData; text: modelData.name; glyph: "server"; path: modelData.path }
        }
        Repeater {
            model: servers.list
            Line { required property var modelData; text: modelData.name; glyph: "server"; opacity: modelData.path ? 1 : 0.6; path: modelData.path; leaves: modelData.path !== ""; onLeave: servers.leave(modelData.url); onClicked: if (!path) win.connectServer(modelData) }
        }
        Line { text: win.t("net_add"); glyph: "plus"; onClicked: win.connectServer(null) }
    }
}
