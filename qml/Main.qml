import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: app.setting("width", 1180); height: app.setting("height", 740); minimumWidth: 420; minimumHeight: 360
    visible: true
    title: page ? where(page.path) : "TuxFiles"
    color: ground

    // colours: from the system, black where it is dark
    SystemPalette { id: sys }
    readonly property bool dark: sys.window.hslLightness < 0.5
    readonly property color ground: dark ? "#000000" : "#ffffff"
    readonly property color panel: dark ? "#0c0c0d" : "#f7f7f8"
    readonly property color ink: dark ? "#f2f2f3" : "#161618"
    readonly property color dim: dark ? "#9a9aa1" : "#66666d"
    readonly property color line: dark ? "#2a2a2e" : "#dcdce0"
    readonly property color soft: dark ? "#1c1c1f" : "#ececef"
    readonly property color over: dark ? "#151517" : "#f0f0f3"
    readonly property color press: dark ? "#242428" : "#e2e2e6"
    readonly property color accent: sys.highlight
    readonly property color onAccent: accent.hslLightness > 0.62 ? "#000000" : "#ffffff"
    readonly property color chosen: Qt.alpha(accent, dark ? 0.24 : 0.16)
    readonly property color red: dark ? "#f0525a" : "#c92a35"

    // what is remembered
    property bool lines: app.setting("lines", false)
    property int zoom: app.setting("zoom", 72)
    property bool showHidden: app.setting("hidden", false)
    property bool showDetails: app.setting("details", true)
    property string sort: app.setting("sort", "name")
    property bool sortDown: app.setting("sortDown", false)
    onLinesChanged: app.keep("lines", lines)
    onZoomChanged: app.keep("zoom", zoom)
    onShowHiddenChanged: app.keep("hidden", showHidden)
    onShowDetailsChanged: app.keep("details", showDetails)
    onSortChanged: app.keep("sort", sort)
    onSortDownChanged: app.keep("sortDown", sortDown)
    onClosing: event => {
        if (work.busy) {
            event.accepted = false
            sheet.show({title: t("still_working"), body: t("still_working_note"), answers: [{text: t("wait"), main: true}, {text: t("stop_close"), act: () => { work.stop(); leaving.start() }}]})
        } else if (visibility === Window.Windowed) { app.keep("width", width); app.keep("height", height) }
    }
    Timer { id: leaving; interval: 100; repeat: true; onTriggered: if (!work.busy) Qt.quit() }

    function t(key) { return app.texts[key] || key }
    function name(n) { return n[0] === "@" ? t(n.slice(1)) : n }
    function why(w) { return w[0] === "@" ? t("err_" + w.slice(1)) : w }
    function where(path) { return path === "computer:" ? t("computer") : path === "trash:" ? t("trash") : path === app.home ? t("home") : path === "/" ? t("system") : path.split("/").pop() }
    function lasts(s) { return s < 60 ? t("seconds_left").arg(Math.max(1, s)) : s < 3600 ? t("minutes_left").arg(Math.round(s / 60)) : t("hours_left").arg((s / 3600).toFixed(1)) }
    function diskGlyph(kind) { return ({usb: "device-usb", disc: "disc", network: "server"})[kind] || "server-2" }
    function sorry(title, body) { sheet.show({title: title, body: body, answers: [{text: t("ok"), main: true}]}) }

    // tabs
    readonly property var page: { pages.count; const it = pages.itemAt(bar.now); return it || null }
    readonly property var folder: page ? page.folder : null
    readonly property bool inFolder: page && !page.computer && !page.bin
    ListModel { id: tabs }
    function openTab(path) { tabs.append({start: path}); bar.now = tabs.count - 1 }
    function closeTab(i) {
        if (tabs.count === 1) return win.close()
        const now = bar.now
        tabs.remove(i)
        bar.now = Math.min(now > i ? now - 1 : now, tabs.count - 1)
    }
    Component.onCompleted: { if (app.start.length) app.start.forEach(p => openTab(p)); else openTab("computer:") }

    // what is done
    function go(path) { page.go(path) }
    function up() { const to = page.computer ? "" : page.bin || page.path === "/" ? "computer:" : app.parentOf(page.path); page.go(to) }
    function enter(disk) { if (disk.path) page.go(disk.path); else places.mount(disk.id) }
    function chosen_() { return folder && !page.computer ? folder.paths() : [] }
    function copy(cut) { const p = chosen_(); if (p.length && !(page.bin && cut)) app.put(p, cut) }
    function paste() { if (!inFolder) return; const it = app.take(); if (!it.paths || !it.paths.length) return; if (it.cut) work.move(it.paths, page.path); else work.copy(it.paths, page.path) }
    function toTrash() { const p = chosen_(); if (!p.length) return; if (page.bin) erase(); else work.bin(p) }
    function erase(all) {
        if (all) folder.pickAll()
        const p = chosen_()
        if (p.length) sheet.show({title: p.length === 1 ? t("erase_one").arg(folder.at(folder.current).name || p[0].split("/").pop()) : t("erase_many").arg(p.length), body: t("erase_note"), answers: [{text: t("erase"), main: true, danger: true, act: () => work.erase(p)}, {text: t("cancel")}]})
    }
    function restore() { const p = chosen_(); if (page.bin && p.length) work.restore(p) }
    function rename() { if (inFolder && folder.selected === 1) page.files.rename(folder.current) }
    function create(file) {
        if (!inFolder) return
        const path = work.create(page.path, file ? t("new_file_name") : t("new_folder_name"), file)
        if (!path) return sorry(t("cannot_create"), t("cannot_create_note"))
        clearFilter(); folder.pickPaths([path]); folder.refresh(); naming.path = path; naming.left = 30; naming.start()
    }
    Timer { id: naming; property string path; property int left; interval: 50; repeat: true; onTriggered: { if (folder && folder.selected === 1 && folder.at(folder.current).path === path) { stop(); page.files.rename(folder.current) } else if (--left < 0) stop() } }
    function sortBy(s) { if (sort === s) sortDown = !sortDown; else { sort = s; sortDown = s === "when" || s === "size" } }
    function zoomBy(step) { zoom = Math.max(40, Math.min(176, zoom + step * 16)) }
    function typeFilter(text) { filter.text += text; filter.forceActiveFocus() }
    function clearFilter() { filter.text = ""; if (page) page.focusHere() }
    function copyPlace() { const p = chosen_(); app.copyText(p.length ? p.join("\n") : page.path) }
    function terminal() { if (inFolder && !app.terminal(page.path)) sorry(t("no_terminal"), "") }
    readonly property int many: folder && !page.computer ? folder.selected : 0

    Connections {
        target: work
        function onAsked(what) {
            const about = (label, size, when) => label + (what.dir ? "" : "  " + app.size(size)) + "  ·  " + app.date(when)
            const say = (w) => (all) => work.answer(w, all)
            sheet.show({title: t("exists_title").arg(what.name), body: about(t("exists_new"), what.fromSize, what.fromWhen) + "\n" + about(t("exists_old"), what.toSize, what.toWhen) + "\n\n" + t("exists_note"),
                tick: t("for_all"), answers: [{text: t("replace"), act: say("replace")}, {text: t("skip"), act: say("skip")}, {text: t("keep_both"), main: true, act: say("both")}], closing: () => work.answer("stop", false)})
        }
        function onFinished(kind, now, errors) {
            if (inFolder) { const here = now.filter(p => app.parentOf(p) === page.path); if (here.length && kind !== "trash") folder.pickPaths(here) }
            if (folder) folder.refresh()
            places.refresh()
            if (errors.length) sorry(errors.length === 1 ? t("failed_one") : t("failed_many").arg(errors.length), errors.slice(0, 5).map(e => { const p = e.split("\n"); return p[0].split("/").pop() + ": " + why(p.slice(1).join(" ")) }).join("\n") + (errors.length > 5 ? "\n…" : ""))
        }
    }
    Connections {
        target: places
        function onMounted(id, path) { page.go(path) }
        function onFailed(w) { sorry(t("disk_failed"), w) }
        function onUnmounted(id) { toast.say(t("can_remove")) }
    }

    // keys
    component Key: Shortcut { context: Qt.WindowShortcut }
    readonly property bool typing: activeFocusItem instanceof TextInput
    Key { sequences: ["Ctrl+C"]; enabled: !win.typing; onActivated: win.copy(false) }
    Key { sequences: ["Ctrl+X"]; enabled: !win.typing; onActivated: win.copy(true) }
    Key { sequences: ["Ctrl+V"]; enabled: !win.typing; onActivated: win.paste() }
    Key { sequences: ["Ctrl+Z"]; enabled: !win.typing; onActivated: work.undo() }
    Key { sequences: ["Ctrl+A"]; enabled: !win.typing; onActivated: if (win.folder) win.folder.pickAll() }
    Key { sequences: ["Delete"]; enabled: !win.typing; onActivated: win.toTrash() }
    Key { sequences: ["Shift+Delete"]; enabled: !win.typing; onActivated: win.erase() }
    Key { sequences: ["F2"]; onActivated: win.rename() }
    Key { sequences: ["F5", "Ctrl+R"]; onActivated: { win.folder.refresh(); places.refresh() } }
    Key { sequences: ["Ctrl+H"]; onActivated: win.showHidden = !win.showHidden }
    Key { sequences: ["Ctrl+T"]; onActivated: win.openTab(win.page.path) }
    Key { sequences: ["Ctrl+W"]; onActivated: win.closeTab(bar.now) }
    Key { sequences: ["Ctrl+Tab"]; onActivated: bar.now = (bar.now + 1) % tabs.count }
    Key { sequences: ["Ctrl+Shift+Tab"]; onActivated: bar.now = (bar.now + tabs.count - 1) % tabs.count }
    Key { sequences: ["Ctrl+L", "Alt+D"]; onActivated: trail.edit() }
    Key { sequences: ["Ctrl+F"]; onActivated: filter.forceActiveFocus() }
    Key { sequences: ["Ctrl+Shift+N"]; onActivated: win.create(false) }
    Key { sequences: ["Alt+Left", "Back"]; onActivated: win.page.goBack() }
    Key { sequences: ["Alt+Right", "Forward"]; onActivated: win.page.goForth() }
    Key { sequences: ["Alt+Up"]; onActivated: win.up() }
    Key { sequences: ["Alt+Home"]; onActivated: win.go(app.home) }
    Key { sequences: ["Ctrl++", "Ctrl+="]; onActivated: win.zoomBy(1) }
    Key { sequences: ["Ctrl+-"]; onActivated: win.zoomBy(-1) }
    Key { sequences: ["Ctrl+1"]; onActivated: win.lines = false }
    Key { sequences: ["Ctrl+2"]; onActivated: win.lines = true }
    Key { sequences: ["F4"]; onActivated: win.terminal() }
    Key { sequences: ["Alt+Return"]; onActivated: win.showDetails = !win.showDetails }
    TapHandler { acceptedButtons: Qt.BackButton; onTapped: win.page.goBack() }
    TapHandler { acceptedButtons: Qt.ForwardButton; onTapped: win.page.goForth() }

    component Panel: Menu {
        topPadding: 6; bottomPadding: 6
        background: Rectangle { implicitWidth: 260; radius: 16; color: win.panel; border.color: win.line }
        delegate: Component { Choice {} }
    }
    component Split: MenuSeparator { height: visible ? implicitHeight : 0; padding: 5; leftPadding: 14; rightPadding: 14; contentItem: Rectangle { implicitHeight: 1; color: win.line } }

    ColumnLayout {
        anchors.fill: parent; spacing: 0

        // the tabs
        Item {
            id: bar
            property int now: 0
            Layout.fillWidth: true; Layout.preferredHeight: 44
            onNowChanged: Qt.callLater(() => { filter.text = win.folder ? win.folder.filter : ""; if (win.page) win.page.focusHere() })
            Row {
                x: 10; y: 6; height: 36; spacing: 4
                Repeater {
                    model: tabs
                    AbstractButton {
                        id: tab
                        required property int index
                        readonly property bool on: bar.now === index
                        readonly property var its: { pages.count; return pages.itemAt(index) }
                        width: Math.min(210, (bar.width - 70) / tabs.count - 4); height: 36; hoverEnabled: true; focusPolicy: Qt.NoFocus
                        text: its ? win.where(its.path) : ""
                        background: Rectangle { radius: 12; color: tab.on ? win.soft : tab.hovered ? win.over : "transparent"; border.color: win.line; border.width: tab.on ? 1 : 0 }
                        contentItem: Item {
                            Glyph { x: 6; anchors.verticalCenter: parent.verticalCenter; side: 16; name: tab.its ? (tab.its.computer ? "device-desktop" : tab.its.bin ? "trash" : tab.its.path === app.home ? "home" : "folder") : "" }
                            Label { anchors { left: parent.left; leftMargin: 30; right: parent.right; rightMargin: 28; verticalCenter: parent.verticalCenter } text: tab.text; elide: Text.ElideRight; color: tab.on ? win.ink : win.dim }
                        }
                        Tool { anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter } visible: tab.on || tab.hovered; implicitHeight: 28; implicitWidth: 28; glyph: "x"; hint: win.t("close_tab"); onClicked: win.closeTab(tab.index) }
                        TapHandler { acceptedButtons: Qt.MiddleButton; onTapped: win.closeTab(tab.index) }
                        onClicked: bar.now = index
                    }
                }
                Tool { glyph: "plus"; hint: win.t("new_tab"); onClicked: win.openTab("computer:") }
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: win.line }

        // where it is
        RowLayout {
            Layout.fillWidth: true; Layout.margins: 8; Layout.bottomMargin: 4; spacing: 2
            Tool { glyph: "menu-2"; hint: win.t("side"); visible: win.width < 760; onClicked: drawer.open() }
            Tool { glyph: "arrow-left"; hint: win.t("back"); enabled: win.page && win.page.back.length > 0; onClicked: win.page.goBack() }
            Tool { glyph: "arrow-right"; hint: win.t("forward"); enabled: win.page && win.page.forth.length > 0; onClicked: win.page.goForth() }
            Tool { glyph: "arrow-up"; hint: win.t("up"); enabled: win.page && !win.page.computer; onClicked: win.up() }
            Rectangle {
                id: trail
                property bool editing: false
                function edit() { editing = true; address.text = win.page.path; address.forceActiveFocus(); address.selectAll() }
                Layout.fillWidth: true; Layout.preferredHeight: 38; Layout.leftMargin: 6; Layout.rightMargin: 6
                radius: 12; color: win.panel; border.color: editing ? win.accent : win.line
                MouseArea { anchors.fill: parent; onClicked: trail.edit() }
                ListView {
                    id: steps
                    visible: !trail.editing
                    anchors { fill: parent; margins: 3 } orientation: ListView.Horizontal; clip: true; interactive: contentWidth > width; onCountChanged: Qt.callLater(positionViewAtEnd)
                    width: parent.width
                    model: {
                        if (!win.page) return []
                        const p = win.page.path
                        if (!p.startsWith("/")) return [p]
                        const all = [], home = app.home
                        let at = p
                        while (at) { all.unshift(at); if (at === home || at === "/") break; at = app.parentOf(at) }
                        return all
                    }
                    delegate: Row {
                        id: st
                        required property string modelData
                        required property int index
                        height: steps.height
                        Glyph { visible: st.index > 0; name: "chevron-right"; side: 14; ink: win.dim; anchors.verticalCenter: parent.verticalCenter }
                        Tool { text: win.where(st.modelData); hint: ""; implicitHeight: 32; onClicked: win.go(st.modelData) }
                    }
                }
                TextField {
                    id: address
                    visible: trail.editing; anchors.fill: parent; leftPadding: 14; verticalAlignment: Text.AlignVCenter; color: win.ink; selectionColor: win.accent; selectedTextColor: win.onAccent; background: null
                    onAccepted: { const to = app.reach(text, win.page.path); if (to) { trail.editing = false; win.go(to); win.page.focusHere() } else { win.sorry(win.t("not_there"), text) } }
                    onActiveFocusChanged: if (!activeFocus) trail.editing = false
                    Keys.onEscapePressed: { trail.editing = false; win.page.focusHere() }
                }
            }
            TextField {
                id: filter
                Layout.preferredWidth: Math.min(230, win.width * 0.26); Layout.preferredHeight: 38
                enabled: win.page && !win.page.computer
                leftPadding: 36; rightPadding: 32; color: win.ink; placeholderText: win.t("filter"); placeholderTextColor: win.dim; selectionColor: win.accent; selectedTextColor: win.onAccent; verticalAlignment: Text.AlignVCenter
                background: Rectangle { radius: 12; color: win.panel; border.color: filter.activeFocus ? win.accent : win.line; Glyph { x: 11; anchors.verticalCenter: parent.verticalCenter; name: "search"; side: 16; ink: win.dim } }
                Tool { visible: filter.text; anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter } implicitWidth: 28; implicitHeight: 28; glyph: "x"; hint: win.t("clear"); onClicked: win.clearFilter() }
                onTextChanged: if (win.folder) win.folder.filter = text
                Keys.onEscapePressed: win.clearFilter()
                Keys.onDownPressed: { if (win.folder.count) win.folder.pick(0); win.page.focusHere() }
                onAccepted: { if (win.folder.count === 1) { win.page.open(0) } else if (win.folder.count) { win.folder.pick(0); win.page.focusHere() } }
            }
            Connections { target: win.folder; function onPathChanged() { filter.text = "" } }
        }

        // what can be done
        RowLayout {
            id: ribbon
            readonly property bool tight: win.width < 980
            Layout.fillWidth: true; Layout.leftMargin: 8; Layout.rightMargin: 8; Layout.bottomMargin: 6; spacing: 2
            Tool { glyph: "plus"; text: win.t("new"); enabled: win.inFolder; onClicked: fresh.popup(this, 0, height + 4) }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 20; Layout.margins: 6; color: win.line }
            Tool { glyph: "cut"; hint: win.t("cut"); enabled: win.many > 0 && win.inFolder; onClicked: win.copy(true) }
            Tool { glyph: "copy"; hint: win.t("copy"); enabled: win.many > 0; onClicked: win.copy(false) }
            Tool { glyph: "clipboard"; hint: win.t("paste"); enabled: win.inFolder && app.canPaste; onClicked: win.paste() }
            Tool { glyph: "edit"; hint: win.t("rename"); enabled: win.many === 1 && win.inFolder; onClicked: win.rename() }
            Tool { glyph: "trash"; hint: win.t("to_trash"); enabled: win.many > 0; visible: !win.page || !win.page.bin; onClicked: win.toTrash() }
            Tool { glyph: "history"; text: win.t("restore"); enabled: win.many > 0; visible: win.page && win.page.bin; onClicked: win.restore() }
            Tool { glyph: "trash-x"; text: win.t("empty_trash"); visible: win.page && win.page.bin; enabled: win.folder && win.folder.count > 0; onClicked: win.erase(true) }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 20; Layout.margins: 6; color: win.line }
            Tool { glyph: "arrow-back-up"; text: win.t("undo"); small: ribbon.tight; hint: work.undoName ? win.t("undo_" + work.undoName) : win.t("undo"); enabled: work.undoName !== "" && !work.busy; onClicked: work.undo() }
            Item { Layout.fillWidth: true }
            Tool { glyph: "arrows-sort"; text: win.t("sort"); small: ribbon.tight; enabled: win.page && !win.page.computer; onClicked: order.popup(this, 0, height + 4) }
            Tool { glyph: "layout-grid"; hint: win.t("icons"); lit: !win.lines; enabled: win.page && !win.page.computer; onClicked: win.lines = false }
            Tool { glyph: "layout-list"; hint: win.t("lines"); lit: win.lines; enabled: win.page && !win.page.computer; onClicked: win.lines = true }
            Tool { glyph: "info-circle"; text: win.t("details"); small: ribbon.tight; lit: win.showDetails; visible: win.width > 860; onClicked: win.showDetails = !win.showDetails }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: win.line }

        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 0
            Side { Layout.preferredWidth: 212; Layout.fillHeight: true; visible: win.width >= 760; here: win.page ? win.page.path : ""; onGo: path => win.go(path); onGoNew: path => { if (path) win.openTab(path) } }
            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: win.line; visible: win.width >= 760 }
            Item {
                Layout.fillWidth: true; Layout.fillHeight: true
                Repeater {
                    id: pages
                    model: tabs
                    Place { required property int index; required property string start; anchors.fill: parent; visible: bar.now === index; enabled: visible; Component.onCompleted: go(start); onMenu: onItem => { if (bin) (onItem ? binMenu : null)?.popup(); else if (onItem) itemMenu.popup(); else folderMenu.popup() } }
                }
                Tasks { anchors { right: parent.right; bottom: parent.bottom; margins: 14 } }
                Rectangle {
                    id: toast
                    function say(text) { words.text = text; opacity = 1; gone.restart() }
                    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 18 }
                    width: words.implicitWidth + 32; height: 40; radius: 14; color: win.panel; border.color: win.line; opacity: 0; visible: opacity > 0
                    Behavior on opacity { NumberAnimation { duration: 160 } }
                    Timer { id: gone; interval: 3000; onTriggered: toast.opacity = 0 }
                    Label { id: words; anchors.centerIn: parent; color: win.ink }
                }
            }
            Rectangle { Layout.preferredWidth: 1; Layout.fillHeight: true; color: win.line; visible: info.visible }
            Flickable {
                id: info
                readonly property var it: { if (!win.folder || win.page.computer) return null; win.folder.selectedSize; win.folder.count; const i = win.folder.current; return win.many === 1 && i >= 0 ? win.folder.at(i) : null }
                readonly property var more: it ? app.details(it.path) : ({})
                visible: win.showDetails && win.width > 860 && win.page && !win.page.computer
                Layout.preferredWidth: 256; Layout.fillHeight: true; contentHeight: facts.height + 32; clip: true
                Column {
                    id: facts
                    x: 16; y: 16; width: parent.width - 32; spacing: 12
                    Item {
                        width: parent.width; height: 150
                        Image { anchors.fill: parent; fillMode: Image.PreserveAspectFit; visible: big.status !== Image.Ready; sourceSize: Qt.size(192, 192); source: "image://icon/" + (info.it ? info.it.icon : win.many > 1 ? "edit-copy,document-multiple,folder" : win.page && win.page.bin ? "user-trash" : "folder-open,folder"); anchors.margins: 24 }
                        Image { id: big; anchors.fill: parent; fillMode: Image.PreserveAspectFit; asynchronous: true; autoTransform: true; sourceSize: Qt.size(448, 448); source: info.it && info.it.picture ? app.url(info.it.path) : "" }
                    }
                    Label { width: parent.width; wrapMode: Text.WrapAtWordBoundaryOrAnywhere; color: win.ink; font.pixelSize: 15; font.weight: Font.Medium; textFormat: Text.PlainText; text: info.it ? info.it.name : win.many > 1 ? win.t("chosen_many").arg(win.many) : win.page ? win.where(win.page.path) : "" }
                    Repeater {
                        model: {
                            const it = info.it, m = info.more, f = win.folder
                            if (!it) return !f ? [] : win.many > 1 ? [[win.t("size"), app.size(f.selectedSize)]] : [[win.t("items"), f.count]]
                            return [[win.t("kind"), it.dir ? win.t("folder") : m.type], it.dir ? (m.items >= 0 ? [win.t("items"), m.items] : null) : [win.t("size"), app.size(it.size)],
                                [it.origin ? win.t("deleted") : win.t("changed"), app.date(it.when)], m.made ? [win.t("made"), app.date(m.made)] : null,
                                it.origin ? [win.t("origin"), it.origin] : null, m.target ? [win.t("points_to"), m.target] : null, m.owner ? [win.t("owner"), m.owner] : null].filter(x => x)
                        }
                        Column {
                            required property var modelData
                            width: facts.width; spacing: 2
                            Label { text: parent.modelData[0]; color: win.dim; font.pixelSize: 12 }
                            Label { width: parent.width; wrapMode: Text.WrapAtWordBoundaryOrAnywhere; text: parent.modelData[1] === undefined ? "" : parent.modelData[1]; color: win.ink; textFormat: Text.PlainText }
                        }
                    }
                }
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: win.line }

        // how many
        RowLayout {
            Layout.fillWidth: true; Layout.preferredHeight: 34; Layout.leftMargin: 18; Layout.rightMargin: 14; spacing: 12
            Label { color: win.dim; font.pixelSize: 12; Layout.fillWidth: true; elide: Text.ElideRight; text: !win.folder || win.page.computer ? "" : (win.folder.count === 1 ? win.t("one_item") : win.t("many_items").arg(win.folder.count)) + (win.many ? "  ·  " + (win.many === 1 ? win.t("chosen_one") : win.t("chosen_many").arg(win.many)) + (win.folder.selectedSize ? "  ·  " + app.size(win.folder.selectedSize) : "") : "") }
            Slider {
                id: slide
                visible: win.page && !win.page.computer && !win.lines; from: 40; to: 176; stepSize: 8; value: win.zoom; onMoved: win.zoom = value; focusPolicy: Qt.NoFocus
                Layout.preferredWidth: 130; Layout.preferredHeight: 24
                background: Rectangle { x: 8; y: 11; width: slide.width - 16; height: 3; radius: 2; color: win.soft; Rectangle { width: parent.width * slide.position; height: 3; radius: 2; color: win.accent } }
                handle: Rectangle { x: 8 + slide.position * (slide.width - 16) - 7; y: 5; width: 14; height: 14; radius: 7; color: win.ink }
            }
        }
    }

    Drawer { id: drawer; width: 250; height: win.height; background: Rectangle { color: win.panel; Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: win.line } } Side { anchors.fill: parent; here: win.page ? win.page.path : ""; onGo: path => { drawer.close(); win.go(path) } } }
    Sheet { id: sheet }

    Panel {
        id: fresh
        Choice { glyph: "folder-plus"; text: win.t("new_folder"); keys: "Ctrl+Shift+N"; onTriggered: win.create(false) }
        Choice { glyph: "file-plus"; text: win.t("new_file"); onTriggered: win.create(true) }
    }
    Panel {
        id: order
        Choice { text: win.t("name"); checkable: true; checked: win.sort === "name"; onTriggered: win.sort = "name" }
        Choice { text: win.t("changed"); checkable: true; checked: win.sort === "when"; onTriggered: win.sort = "when" }
        Choice { text: win.t("kind"); checkable: true; checked: win.sort === "kind"; onTriggered: win.sort = "kind" }
        Choice { text: win.t("size"); checkable: true; checked: win.sort === "size"; onTriggered: win.sort = "size" }
        Split {}
        Choice { text: win.t("backwards"); checkable: true; checked: win.sortDown; onTriggered: win.sortDown = !win.sortDown }
        Choice { text: win.t("show_hidden"); keys: "Ctrl+H"; checkable: true; checked: win.showHidden; onTriggered: win.showHidden = !win.showHidden }
    }
    component Quick: Row {
        required property var menu
        leftPadding: 8; rightPadding: 8; bottomPadding: 2; spacing: 3
        Tool { width: 46; glyph: "cut"; hint: win.t("cut"); onClicked: { menu.close(); win.copy(true) } }
        Tool { width: 46; glyph: "copy"; hint: win.t("copy"); onClicked: { menu.close(); win.copy(false) } }
        Tool { width: 46; glyph: "clipboard"; hint: win.t("paste"); enabled: app.canPaste; onClicked: { menu.close(); win.paste() } }
        Tool { width: 46; glyph: "edit"; hint: win.t("rename"); enabled: win.many === 1; onClicked: { menu.close(); win.rename() } }
        Tool { width: 46; glyph: "trash"; hint: win.t("to_trash"); onClicked: { menu.close(); win.toTrash() } }
    }
    Panel {
        id: itemMenu
        readonly property var it: visible && win.many === 1 ? win.folder.at(win.folder.current) : ({})
        Quick { menu: itemMenu }
        Split {}
        Choice { glyph: "folder"; text: win.t("open"); keys: "Enter"; visible: win.many === 1; onTriggered: win.page.open(win.folder.current) }
        Choice { glyph: "plus"; text: win.t("open_tab"); visible: !!itemMenu.it.dir; onTriggered: win.openTab(itemMenu.it.path || win.chosen_()[0]) }
        Choice { glyph: "clipboard"; text: win.t("copy_place"); onTriggered: win.copyPlace() }
        Choice { glyph: "info-circle"; text: win.t("details"); keys: "Alt+Enter"; onTriggered: win.showDetails = true }
        Split {}
        Choice { glyph: "trash-x"; text: win.t("erase_forever"); keys: "Shift+Del"; danger: true; onTriggered: win.erase() }
    }
    Panel {
        id: folderMenu
        Choice { glyph: "folder-plus"; text: win.t("new_folder"); keys: "Ctrl+Shift+N"; onTriggered: win.create(false) }
        Choice { glyph: "file-plus"; text: win.t("new_file"); onTriggered: win.create(true) }
        Split {}
        Choice { glyph: "clipboard"; text: win.t("paste"); keys: "Ctrl+V"; enabled: app.canPaste; onTriggered: win.paste() }
        Choice { glyph: "select-all"; text: win.t("choose_all"); keys: "Ctrl+A"; onTriggered: win.folder.pickAll() }
        Choice { glyph: "arrow-back-up"; text: work.undoName ? win.t("undo_" + work.undoName) : win.t("undo"); keys: "Ctrl+Z"; enabled: work.undoName !== ""; onTriggered: work.undo() }
        Split {}
        Choice { glyph: "terminal-2"; text: win.t("terminal"); keys: "F4"; onTriggered: win.terminal() }
        Choice { glyph: "eye"; text: win.t("show_hidden"); keys: "Ctrl+H"; onTriggered: win.showHidden = !win.showHidden }
        Choice { glyph: "refresh"; text: win.t("refresh"); keys: "F5"; onTriggered: win.folder.refresh() }
    }
    Panel {
        id: binMenu
        Choice { glyph: "history"; text: win.t("restore"); onTriggered: win.restore() }
        Split {}
        Choice { glyph: "trash-x"; text: win.t("erase_forever"); danger: true; onTriggered: win.erase() }
    }
}
