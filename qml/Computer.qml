import QtQuick
import QtQuick.Controls

Flickable {
    id: me
    signal go(string path)
    contentHeight: all.height + 40; clip: true
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    component Head: Label { topPadding: 6; color: win.dim; font.pixelSize: win.px(13) }
    component Card: AbstractButton {
        id: c
        property string glyph
        property string note
        property real used: -1
        property bool leaves: false
        signal leave()
        width: all.cell; height: used >= 0 || note ? 92 : 64; hoverEnabled: true
        background: Rectangle { radius: win.r(16); color: c.down ? win.press : c.hovered ? win.over : win.panel; border.color: c.activeFocus ? win.accent : win.line }
        contentItem: Item {
            Glyph { id: g; x: 10; anchors.verticalCenter: parent.verticalCenter; name: c.glyph; side: 30 }
            Column {
                anchors { left: g.right; leftMargin: 16; right: parent.right; rightMargin: c.leaves ? 44 : 10; verticalCenter: parent.verticalCenter }
                spacing: 7
                Label { width: parent.width; horizontalAlignment: Text.AlignLeft; text: c.text; elide: Text.ElideRight; color: win.ink; font.weight: Font.Medium }
                Rectangle {
                    visible: c.used >= 0; width: parent.width; height: 6; radius: 3; color: win.soft
                    Rectangle { width: Math.max(6, parent.width * Math.min(1, c.used)); height: 6; radius: 3; color: c.used >= 0.9 ? win.red : win.accent }
                }
                Label { visible: c.note; width: parent.width; horizontalAlignment: Text.AlignLeft; text: c.note; elide: Text.ElideRight; color: win.dim; font.pixelSize: win.px(12) }
            }
        }
        Tool { visible: c.leaves; anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter } glyph: "player-eject"; hint: win.t("eject"); onClicked: c.leave() }
        Keys.onReturnPressed: clicked()
    }
    property string at
    readonly property bool whole: at === "computer:"      // or the partitions of one disk
    readonly property var disk: whole ? null : win.diskAt(at)
    onDiskChanged: if (visible && !whole && !disk && at.startsWith("computer:/")) me.go("computer:")   // it was taken out
    component Disk: Card {
        required property var modelData
        readonly property bool open: modelData.parts.length > 0 && modelData.parts.every(p => p.free >= 0 || !p.path || p.closed) && modelData.parts.some(p => p.free >= 0)
        readonly property real unused: modelData.parts.reduce((n, p) => n + Math.max(0, p.free), 0)
        text: win.diskName(modelData); glyph: win.diskGlyph(modelData.kind)
        used: open ? 1 - unused / modelData.total : -1
        note: open ? win.t("free_of").arg(app.size(unused)).arg(app.size(modelData.total)) : app.size(modelData.total)
        leaves: modelData.straight && modelData.out && modelData.parts[0].path !== ""
        onLeave: places.unmount(modelData.parts[0].id)
        onClicked: if (modelData.straight) win.enter(modelData.parts[0]); else me.go(modelData.path)
    }
    component Part: Card {
        required property var modelData
        text: win.partName(modelData); glyph: "folder"
        used: modelData.free >= 0 && modelData.total > 0 ? 1 - modelData.free / modelData.total : -1
        note: [used >= 0 ? win.t("free_of").arg(app.size(modelData.free)).arg(app.size(modelData.total)) : app.size(modelData.total), modelData.format].filter(x => x).join("  ·  ")
        leaves: modelData.path !== "" && !modelData.system && modelData.out
        onLeave: places.unmount(modelData.id)
        onClicked: win.enter(modelData)
    }
    component Far: Card {
        required property var modelData
        text: modelData.name; glyph: "server"; note: modelData.server || ""; onClicked: win.enter(modelData)
        used: modelData.free >= 0 && modelData.total > 0 ? 1 - modelData.free / modelData.total : -1
    }

    Column {
        visible: !me.whole
        x: 20; y: 16; width: me.width - 40; spacing: 12
        Head { text: (me.disk ? win.diskName(me.disk) + "  ·  " : "") + win.t("partitions") }
        Flow { width: parent.width; spacing: 12; Repeater { model: me.disk ? me.disk.parts : []; Part {} } }
    }

    Column {
        id: all
        visible: me.whole
        readonly property int across: Math.max(1, Math.floor((width + 12) / 292))
        readonly property real cell: (width - (across - 1) * 12) / across
        x: 20; y: 16; width: me.width - 40; spacing: 12
        Card { width: parent.width; height: 78; text: win.t("home"); glyph: "home"; note: app.home; onClicked: me.go(app.home) }
        Head { text: win.t("devices") }
        Flow { width: parent.width; spacing: 12; Repeater { model: win.disks; Disk {} } }
        Head { text: win.t("network") }
        Flow { width: parent.width; spacing: 12; Repeater { model: places.list.filter(p => p.kind === "network"); Far {} }
            Repeater { model: servers.list; Card { required property var modelData; text: modelData.name; glyph: "server"; note: win.t(modelData.path ? "net_open" : "net_closed"); leaves: modelData.path !== ""; onLeave: servers.leave(modelData.url); onClicked: modelData.path ? me.go(modelData.path) : win.connectServer(modelData) } }
            Card { text: win.t("net_add"); glyph: "plus"; onClicked: win.connectServer(null) }
        }
        Head { text: win.t("folders"); visible: app.folders.length > 1 }
        Flow { width: parent.width; spacing: 12; Repeater { model: app.folders.slice(1); Card { required property var modelData; text: win.name(modelData.name); glyph: modelData.glyph; onClicked: me.go(modelData.path) } } }
    }
}
