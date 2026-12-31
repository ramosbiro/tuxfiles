import QtQuick
import QtQuick.Controls

/** A look at the file without opening it. The arrows go on to the next one. */
Popup {
    id: me
    readonly property var it: opened && win.folder && win.folder.current >= 0 ? win.folder.at(win.folder.current) : null
    readonly property var what: it ? app.peek(it.path) : ({})
    readonly property string path: it ? it.path : ""
    property int number: 1       // the page
    property string picture
    onPathChanged: { number = 1; roll.contentY = 0; ask() }
    function ask() { picture = ""; if (what.kind === "pdf") app.page(path, number) }
    function turn(by) { if (what.kind === "pdf" && number + by > 0) { number += by; app.page(path, number) } }
    Connections { target: app; function onPaged(path, number, picture) { if (path !== me.path || number !== me.number) return; if (picture) me.picture = app.url(picture); else if (number > 1) me.number = number - 1 } }
    parent: Overlay.overlay; anchors.centerIn: parent; modal: true; focus: true; padding: 0
    width: parent ? Math.min(1100, parent.width - 48) : 600; height: parent ? parent.height - 48 : 500
    Overlay.modal: Rectangle { color: "#b3000000" }
    background: Rectangle { radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line }
    onClosed: if (win.page) win.page.focusHere()
    contentItem: FocusScope {
        focus: true
        Keys.onPressed: event => {
            event.accepted = true
            const roll_ = by => roll.contentY = Math.max(0, Math.min(Math.max(0, roll.contentHeight - roll.height), roll.contentY + by))
            if (event.key === Qt.Key_Space || event.key === Qt.Key_Escape) me.close()
            else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) { const row = win.folder.current; me.close(); win.page.open(row) }
            else if (event.key === Qt.Key_PageDown) me.what.kind === "pdf" ? me.turn(1) : roll_(roll.height * 0.9)
            else if (event.key === Qt.Key_PageUp) me.what.kind === "pdf" ? me.turn(-1) : roll_(-roll.height * 0.9)
            else if ([Qt.Key_Left, Qt.Key_Up].indexOf(event.key) >= 0) { if (win.folder.current > 0) win.folder.pick(win.folder.current - 1) }
            else if ([Qt.Key_Right, Qt.Key_Down].indexOf(event.key) >= 0) { if (win.folder.current < win.folder.count - 1) win.folder.pick(win.folder.current + 1) }
            else event.accepted = false
        }
        Item {
            id: head
            width: parent.width; height: 54
            Label { x: 18; anchors.verticalCenter: parent.verticalCenter; width: acts.x - 30; elide: Text.ElideMiddle; textFormat: Text.PlainText; text: me.it ? me.it.name : ""; color: win.ink; font.pixelSize: win.px(15); font.weight: Font.DemiBold }
            Row {
                id: acts
                anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter } spacing: 2
                Tool { visible: me.what.kind === "pdf"; glyph: "chevron-left"; hint: win.t("page_before"); enabled: me.number > 1; onClicked: me.turn(-1) }
                Label { visible: me.what.kind === "pdf"; anchors.verticalCenter: parent.verticalCenter; text: win.t("page_n").arg(me.number); color: win.dim }
                Tool { visible: me.what.kind === "pdf"; glyph: "chevron-right"; hint: win.t("page_next"); onClicked: me.turn(1) }
                Tool { glyph: "external-link"; text: win.t("open"); onClicked: { const row = win.folder.current; me.close(); win.page.open(row) } }
                Tool { glyph: "x"; hint: win.t("close"); onClicked: me.close() }
            }
            Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: win.line }
        }
        Item {
            anchors { fill: parent; topMargin: 54; margins: 1 } clip: true
            Image { id: still; anchors { fill: parent; margins: 14 } visible: ["picture", "pdf"].indexOf(me.what.kind) >= 0; asynchronous: true; autoTransform: true; cache: me.what.kind !== "picture"; fillMode: Image.PreserveAspectFit; sourceSize: me.what.kind === "picture" ? Qt.size(2200, 2200) : undefined; source: me.what.kind === "picture" ? app.url(me.path) : me.what.kind === "pdf" ? me.picture : ""; mipmap: true }
            AnimatedImage { anchors { fill: parent; margins: 14 } visible: me.what.kind === "moving"; fillMode: Image.PreserveAspectFit; source: visible ? app.url(me.path) : "" }
            Flickable {
                id: roll
                anchors { fill: parent; margins: 14 } visible: me.what.kind === "text"; contentHeight: words.height; clip: true; ScrollBar.vertical: ScrollBar {}
                TextEdit { id: words; width: roll.width - 14; readOnly: true; selectByMouse: true; activeFocusOnPress: false; wrapMode: TextEdit.Wrap; textFormat: TextEdit.PlainText; color: win.ink; selectionColor: win.accent; font.family: "monospace"; font.pixelSize: win.px(13); text: me.what.kind === "text" ? me.what.text + (me.what.more ? "\n\n…" : "") : "" }
            }
            // with the sound and video part of Qt it plays; without it, there is the icon
            Loader { id: player; property string media: active ? me.path : ""; anchors { fill: parent; margins: 14 } active: me.opened && (me.what.kind === "video" || me.what.kind === "sound"); source: "Player.qml" }
            Column {
                visible: !!me.it && (["folder", "none"].indexOf(me.what.kind) >= 0 || (me.what.kind === "sound") || (me.what.kind === "video" && player.status === Loader.Error)); anchors.centerIn: parent; anchors.verticalCenterOffset: me.what.kind === "sound" ? -30 : 0; spacing: 10; width: Math.min(420, parent.width - 40)
                Image { anchors.horizontalCenter: parent.horizontalCenter; width: 150; height: 150; sourceSize: Qt.size(300, 300); source: me.it ? "image://icon/" + skin.turn + "/" + me.it.icon : "" }
                Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; color: win.dim; text: !me.it ? "" : me.it.dir ? win.t("many_items").arg(Math.max(0, app.details(me.path).items)) : me.it.kind + "  ·  " + app.size(me.it.size) }
            }
            BusyIndicator { anchors.centerIn: parent; running: still.status === Image.Loading || (me.what.kind === "pdf" && !me.picture); visible: running }
        }
    }
}
