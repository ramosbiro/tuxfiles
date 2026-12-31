import QtQuick
import TuxFiles

/** One tab: where it is, where it was, and what is shown. */
FocusScope {
    id: me
    property string path
    property var back: []
    property var forth: []
    readonly property bool computer: path.startsWith("computer:")
    readonly property bool screen: computer   // it shows no files
    readonly property bool bin: path === "trash:"
    readonly property alias folder: dir
    readonly property alias files: shown
    property var spots: ({})
    signal menu(bool onItem)
    signal touched()
    TapHandler { acceptedButtons: Qt.LeftButton | Qt.RightButton; grabPermissions: PointerHandler.ApprovesTakeOverByAnything; onPressedChanged: if (pressed) me.touched() }

    function go(to, remember) {
        if (!to || to === path) return
        if (path) spots[path] = dir.current >= 0 ? dir.at(dir.current).path : ""
        if (remember !== false && path) { back = back.concat([path]); forth = [] }
        const from = path
        path = to
        if (!screen) {
            dir.path = to
            // going up or back, what one came from is what is chosen
            const spot = from && app.parentOf(from) === to ? from : spots[to]
            if (spot) dir.pickPaths([spot])
        }
        shown.renaming = ""
        focusHere()
    }
    function goBack() { if (!back.length) return; const to = back[back.length - 1]; forth = [path].concat(forth); back = back.slice(0, -1); go(to, false) }
    function goForth() { if (!forth.length) return; const to = forth[0]; back = back.concat([path]); forth = forth.slice(1); go(to, false) }
    function open(row) {
        const it = dir.at(row)
        if (bin) return
        if (it.dir) go(it.path)
        else if (!app.open(it.path)) win.openWith([it.path])
    }
    function focusHere() { if (computer) comp.forceActiveFocus(); else shown.forceActiveFocus() }

    Folder { id: dir; hidden: win.showHidden; sort: win.sort; down: win.sortDown }
    Computer { id: comp; anchors.fill: parent; visible: me.computer; at: me.path; onGo: path => me.go(path) }
    Files {
        id: shown
        anchors.fill: parent; visible: !me.screen; folder: dir; lines: win.lines || dir.seek !== ""; zoom: win.zoom; focus: true
        onOpened: row => me.open(row)
        onMenu: onItem => me.menu(onItem)
        onZoomed: step => win.zoomBy(step)
        Keys.onPressed: event => {
            if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) return
            if (shown.step(event)) event.accepted = true
            else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) { if (dir.current >= 0) me.open(dir.current); event.accepted = true }
            else if (event.key === Qt.Key_Space) { win.peek(); event.accepted = true }
            else if (event.key === Qt.Key_Backspace) { win.up(); event.accepted = true }
            else if (event.key === Qt.Key_Escape) { if (dir.filter || dir.seek) win.clearFilter(); else dir.pickNone(); event.accepted = true }
            else if (event.text.length === 1 && event.text > " " && event.key !== Qt.Key_Delete) { win.typeFilter(event.text); event.accepted = true }
        }
    }
}
