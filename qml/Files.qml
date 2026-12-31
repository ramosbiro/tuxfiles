import QtQuick
import QtQuick.Controls

/** What is in the folder, in icons or in lines. The mouse is looked after in one place only, below everything. */
Item {
    id: me
    required property var folder
    property bool lines: false
    property int zoom: 72
    property string renaming
    readonly property bool bin: folder.path === "trash:"
    readonly property var view: lines ? list : grid
    signal opened(int row)
    signal menu(bool onItem)
    signal zoomed(int step)

    readonly property real wideSize: 92
    readonly property real wideKind: width > 760 ? 190 : 0
    readonly property real wideWhen: width > 520 ? 150 : 0
    readonly property bool far: bin || folder.seek !== ""    // each thing comes from a place of its own
    readonly property real wideOrigin: far && width > 560 ? width * 0.3 : 0
    property string target: ""          // the folder under what is being dragged

    function rename(row) { renaming = folder.at(row).path; view.positionViewAtIndex(row, GridView.Contain) }
    function finishRename(path, name) {
        if (renaming !== path) return
        renaming = ""; me.forceActiveFocus()
        if (!name || name === path.split("/").pop()) return
        const why = work.rename(path, name)
        if (why) win.sorry(win.t("cannot_rename"), win.why(why))
        else { folder.pickPaths([path.slice(0, path.lastIndexOf("/") + 1) + name]); folder.refresh() }
    }
    function step(event) {
        const n = folder.count, across = lines ? 1 : grid.across, now = folder.current
        const deep = Math.max(1, Math.floor(view.height / (lines ? 36 : grid.cellHeight))) * across
        let to = now
        switch (event.key) {
        case Qt.Key_Left: if (lines) return false; to = now - 1; break
        case Qt.Key_Right: if (lines) return false; to = now + 1; break
        case Qt.Key_Up: to = now - across; break
        case Qt.Key_Down: to = now + across; break
        case Qt.Key_Home: to = 0; break
        case Qt.Key_End: to = n - 1; break
        case Qt.Key_PageUp: to = Math.max(0, now - deep); break
        case Qt.Key_PageDown: to = Math.min(n - 1, now + deep); break
        default: return false
        }
        if (!n) return true
        if (now < 0 && [Qt.Key_Left, Qt.Key_Right, Qt.Key_Up, Qt.Key_Down].indexOf(event.key) >= 0) to = 0
        if (to < 0 || to >= n) to = event.key === Qt.Key_Down && Math.floor(now / across) < Math.floor((n - 1) / across) ? n - 1 : now
        folder.pick(to, false, !!(event.modifiers & Qt.ShiftModifier))
        view.positionViewAtIndex(to, GridView.Contain)
        return true
    }

    component Name: Item {
        id: nm
        property string path
        property string text
        property bool centre: false
        property int lines: 1
        implicitHeight: words.implicitHeight
        Label {
            id: words
            visible: me.renaming !== nm.path
            width: parent.width; text: nm.text; color: win.ink; textFormat: Text.PlainText
            horizontalAlignment: nm.centre ? Text.AlignHCenter : Text.AlignLeft
            wrapMode: nm.lines > 1 ? Text.WrapAtWordBoundaryOrAnywhere : Text.NoWrap; maximumLineCount: nm.lines; elide: nm.lines > 1 ? Text.ElideRight : Text.ElideMiddle
        }
        Loader {
            active: me.renaming === nm.path; width: parent.width; anchors.verticalCenter: nm.centre ? undefined : parent.verticalCenter
            sourceComponent: TextField {
                id: field
                text: nm.text; color: win.ink; selectionColor: win.accent; selectedTextColor: win.overAccent
                horizontalAlignment: nm.centre ? Text.AlignHCenter : Text.AlignLeft
                padding: 4; background: Rectangle { radius: 8; color: win.ground; border.color: win.accent }
                Component.onCompleted: { forceActiveFocus(); const row = me.folder.at(me.folder.current), dot = text.lastIndexOf("."); select(0, !row.dir && dot > 0 ? dot : text.length) }
                Keys.onEscapePressed: { me.renaming = ""; me.forceActiveFocus() }
                onAccepted: me.finishRename(nm.path, text)
                onActiveFocusChanged: if (!activeFocus) me.finishRename(nm.path, text)
            }
        }
    }
    component Picture: Item {
        id: pic
        property string path
        property string icon
        property bool picture: false
        property bool link: false
        property int side: 48
        width: side; height: side
        Image { anchors.fill: parent; visible: thumb.status !== Image.Ready; source: "image://icon/" + skin.turn + "/" + pic.icon; sourceSize: Qt.size(pic.side * Screen.devicePixelRatio, pic.side * Screen.devicePixelRatio) }
        Image { id: thumb; anchors.fill: parent; asynchronous: true; autoTransform: true; fillMode: Image.PreserveAspectFit; source: win.thumbs && pic.picture && pic.side > 30 ? app.url(pic.path) : ""; sourceSize: Qt.size(256, 256) }
        Rectangle { visible: pic.link; anchors { right: parent.right; bottom: parent.bottom } width: 16; height: 16; radius: 8; color: win.panel; border.color: win.line; Glyph { anchors.centerIn: parent; name: "external-link"; side: 10 } }
    }
    component Mouse: MouseArea {
        id: area
        required property var view
        property bool touch: true
        property point from
        property bool banding: false
        property bool holding: false
        property bool adding: false
        property bool moved: false
        property int late: -1       // of many that are chosen: only when it is let go does one stay alone
        z: -1
        width: view.width; height: Math.max(view.contentHeight, view.height)
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
        function rowAt(x, y) { return view.indexAt(x, y) }
        onPressed: mouse => {
            touch = mouse.source !== Qt.MouseEventNotSynthesized
            late = -1; holding = moved = false; from = Qt.point(mouse.x, mouse.y); me.forceActiveFocus()
            const row = rowAt(mouse.x, mouse.y)
            if (touch) return
            adding = !!(mouse.modifiers & Qt.ControlModifier)
            if (mouse.button === Qt.RightButton) {
                if (row < 0) me.folder.pickNone()
                else if (!me.folder.at(row).picked) me.folder.pick(row)
                me.menu(row >= 0)
            } else if (row < 0) {
                if (!adding) me.folder.pickNone()
            } else if (mouse.button === Qt.LeftButton && !mouse.modifiers && me.folder.at(row).picked) {
                late = row
            } else if (mouse.button === Qt.LeftButton) {
                me.folder.pick(row, adding, !!(mouse.modifiers & Qt.ShiftModifier))
            }
        }
        onPositionChanged: mouse => {
            if (touch || !(pressedButtons & Qt.LeftButton)) return
            if (!banding && Math.abs(mouse.x - from.x) + Math.abs(mouse.y - from.y) < 10) return
            if (!banding && moved) return
            if (!banding && rowAt(from.x, from.y) >= 0) {
                moved = true; late = -1
                const it = me.folder.at(rowAt(from.x, from.y)), all = it.picked ? me.folder.paths() : adding ? me.folder.paths().concat([it.path]) : [it.path]
                if (!me.bin) Qt.callLater(() => app.drag(win, all, it.icon))
                return
            }
            banding = moved = true
            band.x = Math.min(from.x, mouse.x); band.y = Math.min(from.y, mouse.y); band.width = Math.abs(from.x - mouse.x); band.height = Math.abs(from.y - mouse.y)
            const rows = [], n = me.folder.count, across = me.lines ? 1 : view.across, w = me.lines ? width : view.cellWidth, h = me.lines ? 36 : view.cellHeight
            for (let r = Math.max(0, Math.floor(band.y / h)); r <= Math.floor((band.y + band.height) / h); ++r)
                for (let c = Math.max(0, Math.floor(band.x / w)); c <= Math.min(across - 1, Math.floor((band.x + band.width) / w)); ++c)
                    if (r * across + c < n) rows.push(r * across + c)
            me.folder.pickRows(rows, adding)
        }
        onReleased: { banding = false; if (late >= 0) { const row = late; late = -1; me.folder.pick(row) } }
        onCanceled: banding = false
        onClicked: mouse => {
            const row = rowAt(mouse.x, mouse.y)
            if (mouse.button === Qt.MiddleButton && row >= 0 && me.folder.at(row).dir) return win.openTab(me.folder.at(row).path)
            if (!touch && win.oneClick && mouse.button === Qt.LeftButton && row >= 0 && !moved && !(mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier))) return me.opened(row)
            if (!touch || holding) return
            if (row < 0) me.folder.pickNone()
            else if (me.folder.selected > 0) me.folder.pick(row, true)
            else me.opened(row)
        }
        onDoubleClicked: mouse => { const row = rowAt(mouse.x, mouse.y); if (!touch && !win.oneClick && mouse.button === Qt.LeftButton && row >= 0 && !(mouse.modifiers & (Qt.ControlModifier | Qt.ShiftModifier))) me.opened(row) }
        onPressAndHold: mouse => {
            if (!touch) return
            holding = true
            const row = rowAt(mouse.x, mouse.y)
            if (row >= 0 && !me.folder.at(row).picked) me.folder.pick(row)
            me.menu(row >= 0)
        }
        Rectangle { id: band; visible: area.banding; radius: 6; color: Qt.alpha(win.accent, 0.16); border.color: win.accent }
    }
    component Wheel: WheelHandler {
        required property var view
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        target: null
        onWheel: event => {
            if (event.modifiers & Qt.ControlModifier) { me.zoomed(event.angleDelta.y > 0 ? 1 : -1); return }
            const move = event.pixelDelta.y || event.angleDelta.y / 120 * 108
            view.contentY = Math.max(0, Math.min(Math.max(0, view.contentHeight - view.height), view.contentY - move))
        }
    }

    GridView {
        id: grid
        readonly property int across: Math.max(1, Math.floor(width / cellWidth))
        anchors { fill: parent; margins: 10 }
        visible: !me.lines; model: visible ? me.folder : null; clip: true; reuseItems: true
        cellWidth: Math.floor(width / Math.max(1, Math.floor(width / (me.zoom + 48)))); cellHeight: me.zoom + 62
        interactive: gm.touch; boundsBehavior: Flickable.StopAtBounds; currentIndex: -1
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
        HoverHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; onPointChanged: gm.touch = false }
        Mouse { id: gm; parent: grid.contentItem; view: grid }
        Wheel { view: grid }
        delegate: Item {
            required property int index
            required property string name
            required property string path
            required property string icon
            required property bool picture
            required property bool link
            required property bool picked
            required property bool isHidden
            width: grid.cellWidth; height: grid.cellHeight
            Rectangle { anchors { fill: parent; margins: 3 } radius: win.r(14); color: picked || me.target === path ? win.chosen : over.hovered ? win.over : "transparent"; border.width: picked || me.target === path || me.folder.current === index ? 1 : 0; border.color: picked || me.target === path ? win.accent : win.line }
            HoverHandler { id: over; acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad }
            Column {
                x: 8; y: 9; width: parent.width - 16; spacing: 5; opacity: isHidden || app.cut.indexOf(path) >= 0 ? 0.5 : 1
                Picture { anchors.horizontalCenter: parent.horizontalCenter; side: me.zoom; path: parent.parent.path; icon: parent.parent.icon; picture: parent.parent.picture; link: parent.parent.link }
                Name { width: parent.width; path: parent.parent.path; text: parent.parent.name; centre: true; lines: 2 }
            }
        }
    }

    component Column1: AbstractButton {
        id: h
        property string sort
        property bool atEnd: false
        height: 30; visible: width > 0; hoverEnabled: true; focusPolicy: Qt.NoFocus
        contentItem: Item {
            Row {
                spacing: 4; anchors.verticalCenter: parent.verticalCenter; x: h.atEnd ? parent.width - width : 0
                Label { text: h.text; color: h.hovered ? win.ink : win.dim; font.pixelSize: win.px(12) }
                Glyph { side: 13; visible: h.sort && me.folder.sort === h.sort; name: me.folder.down ? "chevron-down" : "chevron-up"; ink: win.dim }
            }
        }
        background: null
        onClicked: win.sortBy(sort)
    }
    Row {
        id: head
        visible: me.lines; x: 18; width: me.width - 36; height: 30
        Column1 { text: win.t("name"); sort: "name"; width: parent.width - me.wideOrigin - me.wideWhen - me.wideKind - me.wideSize; leftPadding: 44 }
        Column1 { text: win.t(me.bin ? "origin" : "folder"); width: me.wideOrigin; enabled: false }
        Column1 { text: me.bin ? win.t("deleted") : win.t("changed"); sort: "when"; width: me.wideWhen }
        Column1 { text: win.t("kind"); sort: "kind"; width: me.wideKind }
        Column1 { text: win.t("size"); sort: "size"; width: me.wideSize; atEnd: true }
    }
    ListView {
        id: list
        anchors { fill: parent; margins: 10; topMargin: 32 }
        visible: me.lines; model: visible ? me.folder : null; clip: true; reuseItems: true
        interactive: lm.touch; boundsBehavior: Flickable.StopAtBounds; currentIndex: -1
        ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
        HoverHandler { acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad; onPointChanged: lm.touch = false }
        Mouse { id: lm; parent: list.contentItem; view: list }
        Wheel { view: list }
        delegate: Item {
            id: one
            required property int index
            required property string name
            required property string path
            required property string icon
            required property string kind
            required property string origin
            required property double size
            required property double when
            required property bool dir
            required property bool link
            required property bool picture
            required property bool picked
            required property bool isHidden
            width: list.width; height: 36
            Rectangle { anchors { fill: parent; margins: 1 } radius: win.r(10); color: one.picked || me.target === one.path ? win.chosen : over.hovered ? win.over : "transparent"; border.width: one.picked || me.target === one.path || me.folder.current === one.index ? 1 : 0; border.color: one.picked || me.target === one.path ? win.accent : win.line }
            HoverHandler { id: over; acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad }
            Row {
                x: 8; width: parent.width - 16; height: parent.height; opacity: one.isHidden || app.cut.indexOf(one.path) >= 0 ? 0.5 : 1
                Item {
                    width: parent.width - me.wideOrigin - me.wideWhen - me.wideKind - me.wideSize; height: parent.height
                    Picture { x: 8; anchors.verticalCenter: parent.verticalCenter; side: 24; path: one.path; icon: one.icon; link: one.link }
                    Name { x: 44; width: parent.width - 56; anchors.verticalCenter: parent.verticalCenter; path: one.path; text: one.name }
                }
                Label { width: me.wideOrigin; visible: width > 0; rightPadding: 12; height: parent.height; verticalAlignment: Text.AlignVCenter; elide: Text.ElideMiddle; color: win.dim; text: one.origin === "." ? win.where(me.folder.path) : one.origin }
                Label { width: me.wideWhen; visible: width > 0; height: parent.height; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight; color: win.dim; text: one.when ? app.date(one.when) : "" }
                Label { width: me.wideKind; visible: width > 0; rightPadding: 12; height: parent.height; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight; color: win.dim; text: one.dir ? win.t("folder") : one.kind }
                Label { width: me.wideSize; height: parent.height; verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignRight; color: win.dim; text: one.dir ? "" : app.size(one.size) }
            }
        }
    }

    Landing {
        id: landing
        anchors.fill: parent
        function rowAt(p) { const v = me.view, q = mapToItem(v, p.x, p.y); return q.y < 0 ? -1 : v.indexAt(q.x + v.contentX, q.y + v.contentY) }
        onPositionChanged: drag => { const row = rowAt(drag), it = row >= 0 ? me.folder.at(row) : null; me.target = it && it.dir && !it.picked && !me.bin ? it.path : "" }
        onExited: me.target = ""
        to: me.target || (me.folder.seek ? "" : me.folder.path)
        Rectangle { anchors { fill: parent; margins: 4 } visible: landing.containsDrag && !me.target && landing.to; color: "transparent"; radius: win.r(14); border.width: 2; border.color: win.accent; opacity: 0.6 }
        Timer { interval: 16; repeat: true; running: landing.containsDrag; onTriggered: { const y = landing.drag.y, v = me.view, by = y < 40 ? -9 : y > landing.height - 40 ? 9 : 0; if (by) v.contentY = Math.max(0, Math.min(Math.max(0, v.contentHeight - v.height), v.contentY + by)) } }
    }

    Column {
        anchors.centerIn: parent; spacing: 12; visible: me.folder.count === 0 && !me.folder.reading; width: Math.min(420, parent.width - 40)
        Glyph { anchors.horizontalCenter: parent.horizontalCenter; side: 42; ink: win.dim; name: me.folder.error ? "eye-off" : me.folder.filter || me.folder.seek ? "search" : me.bin ? "trash" : "folder" }
        Label { width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; color: win.dim; text: me.folder.error ? win.t("cannot_open") + "\n" + me.folder.error : me.folder.filter || me.folder.seek ? win.t("nothing_found") : me.bin ? win.t("trash_empty") : win.t("empty") }
    }
}
