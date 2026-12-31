import QtQuick
import QtQuick.Controls

/** Which program opens it. */
Popup {
    id: me
    property var paths: []
    property var what: ({})
    property string id
    property bool wide: false
    function ask(paths) { me.paths = paths; what = app.programs(paths); id = what.fit && what.fit.length ? what.fit[0].id : ""; wide = !what.fit || !what.fit.length; seek.text = ""; always.checked = false; open(); seek.forceActiveFocus() }
    function run() { if (!id) return; close(); if (!app.openWith(id, paths, always.checked)) win.sorry(win.t("cannot_open"), paths[0]); if (win.page) win.page.focusHere() }
    readonly property var list: {
        const text = seek.text.toLowerCase(), has = p => !text || (p.name + " " + p.about).toLowerCase().indexOf(text) >= 0, fit = what.fit || [], all = what.all || []
        return fit.concat(wide || text ? all : []).filter(has)
    }
    parent: Overlay.overlay; anchors.centerIn: parent; modal: true; focus: true; padding: 20
    width: Math.min(460, parent ? parent.width - 40 : 460); height: Math.min(560, parent ? parent.height - 40 : 560)
    Overlay.modal: Rectangle { color: "#99000000" }
    background: Rectangle { radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line }
    contentItem: Item {
        Column {
            id: top
            width: parent.width; spacing: 12
            Label { width: parent.width; text: win.t("open_with"); color: win.ink; font.pixelSize: win.px(17); font.weight: Font.DemiBold }
            Label { width: parent.width; text: (me.paths.length === 1 ? me.paths[0].split("/").pop() : win.t("chosen_many").arg(me.paths.length)) + (me.what.one ? "  ·  " + me.what.name : ""); color: win.dim; elide: Text.ElideMiddle }
            TextField {
                id: seek
                width: parent.width; height: 38; leftPadding: 36; color: win.ink; placeholderText: win.t("find_program"); placeholderTextColor: win.dim; selectionColor: win.accent
                background: Rectangle { radius: win.r(12); color: win.ground; border.width: 1; border.color: seek.activeFocus ? win.accent : win.line; Glyph { x: 11; anchors.verticalCenter: parent.verticalCenter; name: "search"; side: 16; ink: win.dim } }
                onTextChanged: if (me.list.length && text) me.id = me.list[0].id
                onAccepted: me.run()
                function by(n) { const at = me.list.findIndex(p => p.id === me.id), to = Math.max(0, Math.min(me.list.length - 1, at + n)); if (me.list.length) { me.id = me.list[to].id; view.positionViewAtIndex(to, ListView.Contain) } }
                Keys.onDownPressed: by(1)
                Keys.onUpPressed: by(-1)
            }
        }
        ListView {
            id: view
            anchors { top: top.bottom; topMargin: 10; bottom: foot.top; bottomMargin: 10 } width: parent.width; clip: true; model: me.list; ScrollBar.vertical: ScrollBar {}
            delegate: ItemDelegate {
                id: p
                required property var modelData
                readonly property bool on: me.id === modelData.id
                width: view.width; height: 46; hoverEnabled: true; Accessible.name: modelData.name
                background: Rectangle { radius: win.r(12); color: p.on ? win.chosen : p.hovered ? win.over : "transparent"; border.width: p.on ? 1 : 0; border.color: win.accent }
                contentItem: Item {
                    Image { x: 2; anchors.verticalCenter: parent.verticalCenter; width: 30; height: 30; sourceSize: Qt.size(60, 60); source: "image://icon/" + skin.turn + "/" + (p.modelData.icon || "application-x-executable") }
                    Label { x: 44; width: parent.width - 48; anchors.verticalCenter: parent.verticalCenter; elide: Text.ElideRight; color: win.ink; text: p.modelData.name + (p.modelData.usual ? "  ·  " + win.t("usual") : "") }
                }
                onClicked: me.id = modelData.id
                onDoubleClicked: me.run()
            }
        }
        Item {
            id: foot
            anchors.bottom: parent.bottom; width: parent.width; height: 84
            CheckBox {
                id: always
                height: 32; text: win.t("always").arg(me.what.name || ""); enabled: !!me.what.one; opacity: enabled ? 1 : 0.4; width: parent.width - (moreButton.visible ? moreButton.width + 10 : 0)
                indicator: Rectangle { width: 20; height: 20; radius: 6; y: 6; color: always.checked ? win.accent : "transparent"; border.color: always.checked ? win.accent : win.dim; Glyph { anchors.centerIn: parent; side: 14; name: "check"; ink: win.overAccent; visible: always.checked } }
                contentItem: Label { leftPadding: 28; text: always.text; color: win.ink; elide: Text.ElideRight; verticalAlignment: Text.AlignVCenter }
            }
            Press { id: moreButton; visible: !me.wide; anchors.right: parent.right; implicitHeight: 32; text: win.t("all_programs"); onClicked: me.wide = true }
            Row { anchors { right: parent.right; bottom: parent.bottom } spacing: 8; Press { text: win.t("cancel"); onClicked: me.close() } Press { main: true; text: win.t("open"); enabled: me.id !== ""; onClicked: me.run() } }
        }
    }
}
