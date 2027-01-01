import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: Math.min(app.setting("width", 1180), Screen.desktopAvailableWidth || 1180); height: Math.min(app.setting("height", 740), (Screen.desktopAvailableHeight || 780) - 40); minimumWidth: 420; minimumHeight: 360
    visible: true
    title: page ? where(page.path) : "TuxFiles"
    color: Qt.alpha(ground, look.air * look.glass / 10000)
    contentItem.opacity: look.glass / 100
    readonly property int hazy: skin.follows ? -1 : look.haze
    onHazyChanged: haze.set(win, hazy)
    readonly property real letter: look.font_s || Qt.application.font.pointSize
    function px(n) { return Math.round(n * letter / Qt.application.font.pointSize) }
    font.pointSize: letter; font.family: look.font || Qt.application.font.family

    // colours: from the system, black where it is dark, or as the look says; what is not said is made from the ground and the ink
    SystemPalette { id: sys }
    readonly property var look: skin.look
    readonly property color main: look.tint || (look.border && look.border !== "auto" ? look.border : "") || look.folder
    readonly property bool dark: look.scheme ? look.scheme === "dark" : sys.window.hslLightness < 0.5
    function hue(v) { return typeof v === "string" ? Qt.color(v) : v }  // before Qt 6.5 a word given to a function is not made into a colour
    function mix(from, to, part: real): color { const a = hue(from), b = hue(to); return Qt.rgba(a.r + (b.r - a.r) * part, a.g + (b.g - a.g) * part, a.b + (b.b - a.b) * part, 1) }
    function pick(value, plain) { return value === "auto" ? main : value || plain }
    function r(n) { return Math.min(n * look.curve / 16, n + 8) }
    readonly property color ground: look.paper === "auto" ? mix(dark ? "#08090b" : "#ffffff", main, dark ? 0.16 : 0.13) : look.paper || (dark ? "#000000" : "#ffffff")
    readonly property bool deep: ground.hslLightness < 0.5   // what is written has to be seen on it
    readonly property color ink: mix(ground, pick(look.ink, deep ? "#f2f2f3" : "#161618"), look.tx_o / 100)
    readonly property color panel: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.05 : 0.03)
    readonly property color card: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.085 : 0.0)
    readonly property color sheetColour: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.045 : 0.045)
    readonly property color edgeLine: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.19 : 0.17)
    readonly property color dim: mix(ground, ink, deep ? 0.64 : 0.68)
    readonly property color line: Qt.alpha(pick(look.line, mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.17 : 0.15)), look.line_o / 100)
    readonly property color soft: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.115 : 0.08)
    readonly property color over: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.085 : 0.06)
    readonly property color press: mix(ground, deep ? "#f2f2f3" : "#161618", deep ? 0.15 : 0.12)
    readonly property color accent: pick(look.accent, sys.highlight)
    function light(from): real { const c = hue(from), f = v => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4); return 0.2126 * f(c.r) + 0.7152 * f(c.g) + 0.0722 * f(c.b) }
    readonly property color overAccent: light(accent) > 0.24 ? "#000000" : "#ffffff"
    readonly property color chosen: Qt.alpha(accent, deep ? 0.24 : 0.16)
    readonly property color red: deep ? "#f0525a" : "#c92a35"
    readonly property color sign: pick(look.lines_c, ink)     // the icons of the buttons
    readonly property color detail: pick(look.glyph, sign)
    readonly property real rim: look.rim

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
    property string first: app.setting("first", "computer")       // computer, home or last
    property bool oneClick: app.setting("oneClick", false)
    property bool askTrash: app.setting("askTrash", false)
    property bool thumbs: app.setting("thumbs", true)
    property bool showSide: app.setting("side", true)
    property real sideWidth: app.setting("sideWidth", 212)
    onSideWidthChanged: app.keep("sideWidth", sideWidth)
    property bool showStatus: app.setting("status", true)
    property bool named: app.setting("words", true)                // next to the drawings of the buttons
    property string hiddenTools: app.setting("hiddenTools", "")    // the buttons that were taken away: "cut copy"
    function has(tool) { return (" " + hiddenTools + " ").indexOf(" " + tool + " ") < 0 }
    function setTool(tool, on) { hiddenTools = hiddenTools.split(" ").filter(x => x && x !== tool).concat(on ? [] : [tool]).join(" ") }
    onFirstChanged: app.keep("first", first)
    onOneClickChanged: app.keep("oneClick", oneClick)
    onAskTrashChanged: app.keep("askTrash", askTrash)
    onThumbsChanged: app.keep("thumbs", thumbs)
    onShowSideChanged: app.keep("side", showSide)
    onShowStatusChanged: app.keep("status", showStatus)
    onNamedChanged: app.keep("words", named)
    onHiddenToolsChanged: app.keep("hiddenTools", hiddenTools)
    function restoreAll() {
        lines = false; zoom = 72; showHidden = false; showDetails = true; sort = "name"; sortDown = false; first = "computer"; oneClick = false; askTrash = false; thumbs = true
        showSide = true; showStatus = true; named = true; hiddenTools = ""; sideWidth = 212; app.speak(""); skin.reset()
    }
    property bool showSettings: false
    function settings() { showSettings = !showSettings; if (!showSettings && page) page.focusHere() }
    onClosing: event => {
        if (work.busy) {
            event.accepted = false
            sheet.show({title: t("still_working"), body: t("still_working_note"), answers: [{text: t("wait"), main: true}, {text: t("stop_close"), act: () => { work.stop(); leaving.start() }}]})
        } else if (visibility === Window.Windowed) { app.keep("width", width); app.keep("height", height) }
        if (event.accepted && page) app.keep("last", page.path)
    }
    Timer { id: leaving; interval: 100; repeat: true; onTriggered: if (!work.busy) Qt.quit() }

    function t(key) { return app.texts[key] || key }
    function name(n) { return n[0] === "@" ? t(n.slice(1)) : n }
    function why(w) { return w[0] === "@" ? t("err_" + w.slice(1)) : w }
    function server(path) { for (const s of servers.list) if (s.path && (path + "/").startsWith(s.path + "/")) return s; return null }
    function where(path) { const s = server(path); return s && s.path === path ? s.name : path === "computer:" ? t("computer") : path === "trash:" ? t("trash") : path === app.home ? t("home") : path.startsWith("computer:/") ? diskName(diskAt(path)) : partAt(path) ? partName(partAt(path)) : path === "/" ? t("system") : path.split("/").pop() }
    // the computer has disks, the disks have partitions, and the files are in them
    readonly property var disks: {
        const all = []
        for (const p of places.list) {
            if (p.kind === "network") continue
            const key = p.disk || p.id
            let d = all.find(x => x.key === key)
            if (!d) all.push(d = {key: key, name: p.diskName, kind: p.kind, total: p.diskTotal || p.total, out: p.out, parts: []})
            d.parts.push(p)
        }
        // a pen drive or a disc with one partition only, or a disk with none, goes right to the files
        for (const d of all) { d.straight = d.parts.length === 1 && (d.out || !d.parts[0].part); d.path = "computer:/" + d.key }
        return all
    }
    function diskAt(path) { return disks.find(d => d.path === path) || null }
    function partAt(path) { return places.list.find(p => p.kind !== "network" && p.path === path) || null }
    function partName(p) { return p.name === "@disk" || p.name === "@removable" ? (p.part ? t("partition_n").arg(p.part) : t(p.name.slice(1))) : name(p.name) }
    function diskName(d) { return !d ? t("disk") : d.straight && d.parts[0].name[0] !== "@" ? d.parts[0].name : d.name || t(d.out ? "removable" : "disk") }
    function above(p) { const d = disks.find(x => x.parts.some(y => y.id === p.id)); return d && !d.straight ? d.path : "computer:" }
    function lasts(s) { return s < 60 ? t("seconds_left").arg(Math.max(1, s)) : s < 3600 ? t("minutes_left").arg(Math.round(s / 60)) : t("hours_left").arg((s / 3600).toFixed(1)) }
    function diskGlyph(kind) { return ({usb: "device-usb", disc: "disc", network: "server"})[kind] || "server-2" }
    function sorry(title, body) { sheet.show({title: title, body: body, answers: [{text: t("ok"), main: true}]}) }

    // tabs
    readonly property var page: { pages.count; const it = pages.itemAt(bar.now); return it ? it.now : null }
    readonly property var other: { pages.count; const it = pages.itemAt(bar.now); return it ? it.other : null }   // the other side, when there are two
    readonly property var folder: page ? page.folder : null
    readonly property bool inFolder: page && !page.screen && !page.bin
    ListModel { id: tabs }
    readonly property bool seeking: folder !== null && folder.seek !== ""
    onPageChanged: if (page) filter.text = page.folder.seek || page.folder.filter
    function split() { pages.itemAt(bar.now).split() }
    function toOther(cut) { const p = chosen_(); if (!p.length || !other || other.screen || other.bin) return; if (cut) work.move(p, other.path); else work.copy(p, other.path) }
    function showIn(path) { page.go(app.parentOf(path)); folder.pickPaths([path]) }
    function openWith(paths) { if (paths.length) chooser.ask(paths) }
    function peek() { if (folder && !page.screen && folder.current >= 0) glance.open() }

    // what is let go here: by itself between disks it is a copy; in the same one nobody knows, and it is asked
    function dropped(urls, to) {
        const p = app.local(urls).filter(x => x !== to && !(to + "/").startsWith(x + "/")), keys = app.keys()
        if (!p.length || to.startsWith("computer:")) return
        if (to === "trash:") return work.bin(p)
        const same = p.filter(x => app.parentOf(x) === to)
        if (keys & Qt.ControlModifier) return work.copy(p, to)
        const away = p.filter(x => same.indexOf(x) < 0)
        if (!away.length) return
        if (keys & Qt.ShiftModifier) return work.move(away, to)
        dropMenu.what = away; dropMenu.to = to; dropMenu.popup()
    }
    function openTab(path) { tabs.append({start: path}); bar.now = tabs.count - 1 }
    function closeTab(i) {
        if (tabs.count === 1) return win.close()
        const now = bar.now
        tabs.remove(i)
        bar.now = Math.min(now > i ? now - 1 : now, tabs.count - 1)
    }
    Component.onCompleted: { const all = app.start.filter(p => p !== "settings:"); showSettings = all.length < app.start.length; haze.set(win, hazy); if (all.length) all.forEach(p => openTab(p)); else openTab(first === "home" ? app.home : first === "last" ? app.reach(app.setting("last", ""), "") || "computer:" : "computer:") }

    // what is done
    function go(path) { page.go(path) }
    function up() { const to = page.path === "computer:" ? "" : page.screen || page.bin ? "computer:" : partAt(page.path) ? above(partAt(page.path)) : page.path === "/" ? "computer:" : app.parentOf(page.path); page.go(to) }
    function enter(disk) { if (disk.closed) asRoot(disk.id); else if (disk.path) page.go(disk.path); else places.mount(disk.id) }
    function asRoot(id) {
        const p = places.list.find(x => x.id === id)
        sheet.show({title: p ? partName(p) : t("disk"), body: t("part_closed"), answers: [{text: t("access"), main: true, act: () => places.unlock(id)}, {text: t("cancel")}]})
    }
    function chosen_() { return folder && !page.screen ? folder.paths() : [] }
    function copy(cut) { const p = chosen_(); if (p.length && !(page.bin && cut)) app.put(p, cut) }
    function paste() { if (!inFolder) return; const it = app.take(); if (!it.paths || !it.paths.length) return; if (it.cut) work.move(it.paths, page.path); else work.copy(it.paths, page.path) }
    function toTrash() { const p = chosen_(); if (!p.length) return; if (page.bin) return erase(); if (!askTrash) return work.bin(p); sheet.show({title: p.length === 1 ? t("trash_one").arg(p[0].split("/").pop()) : t("trash_many").arg(p.length), body: t("trash_note"), answers: [{text: t("to_trash"), main: true, act: () => work.bin(p)}, {text: t("cancel")}]}) }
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
    function clearFilter() { filter.text = ""; if (folder) { folder.filter = ""; folder.look("") } if (page) page.focusHere() }
    function copyPlace() { const p = chosen_(); app.copyText(p.length ? p.join("\n") : page.path) }
    function terminal() { if (inFolder && !app.terminal(page.path)) sorry(t("no_terminal"), "") }
    readonly property int many: folder && !page.screen ? folder.selected : 0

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
        target: skin
        function onInstallEnded(problem) {
            if (!problem) sheet.show({title: t("tuxstyle_ready"), body: t("tuxstyle_ready_note"), answers: [{text: t("open_tuxstyle"), main: true, act: () => skin.open()}, {text: t("later")}]})
            else sheet.show({title: t("tuxstyle_failed"), body: t("get_" + problem) , answers: [{text: t("open_page"), main: true, act: () => app.web("https://github.com/ramosbiro/tuxstyle/releases/latest")}, {text: t("ok")}]})
        }
    }
    function ask(what) { sheet.show(what) }
    function support() { app.web("https://ramosbiro.github.io/apoio/") }
    /** Asked once, after two weeks of use, and never over another question. */
    Timer {
        interval: 4000; running: true
        onTriggered: {
            const now = Date.now() / 1000, since = app.setting("since", 0)
            if (!since) return app.keep("since", Math.floor(now))
            if (app.setting("invited", false) || now - since < 15 * 86400 || sheet.visible || work.busy) return
            app.keep("invited", true)
            sheet.show({title: win.t("support_ask"), body: win.t("support_note"), picture: "qrc:/heart.svg", answers: [{text: win.t("support_yes"), main: true, act: () => win.support()}, {text: win.t("support_no"), first: true}]})
        }
    }
    function getTuxStyle() { sheet.show({title: t("get_title"), body: t("get_note"), answers: [{text: t("get"), main: true, act: () => skin.install()}, {text: t("cancel")}]}) }
    Connections {
        target: places
        function onMounted(id, path) { page.go(path) }
        function onLocked(id) { win.asRoot(id) }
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
    Key { sequences: ["Ctrl+,"]; onActivated: win.settings() }
    Key { sequences: ["F3"]; onActivated: win.split() }
    Key { sequences: ["F6"]; enabled: win.other !== null; onActivated: { const it = pages.itemAt(bar.now); it.second = !it.second; it.now.focusHere() } }
    Key { sequences: ["F4"]; onActivated: win.terminal() }
    Key { sequences: ["Alt+Return"]; onActivated: win.showDetails = !win.showDetails }
    TapHandler { acceptedButtons: Qt.BackButton; onTapped: win.page.goBack() }
    TapHandler { acceptedButtons: Qt.ForwardButton; onTapped: win.page.goForth() }

    component Panel: Menu {
        id: pan
        width: { let w = 240; for (let i = 0; i < count; i++) w = Math.max(w, itemAt(i)?.need ?? 0); return Math.ceil(w) }
        topPadding: 6; bottomPadding: 6
        background: Rectangle { implicitWidth: 240; radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line }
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
                        readonly property var its: { pages.count; const it = pages.itemAt(index); return it ? it.now : null }
                        width: Math.min(210, (bar.width - 70) / tabs.count - 4); height: 36; hoverEnabled: true; focusPolicy: Qt.NoFocus
                        text: its ? win.where(its.path) : ""
                        background: Rectangle { radius: win.r(12); color: tab.on ? win.soft : tab.hovered ? win.over : "transparent"; border.color: win.line; border.width: tab.on ? 1 : 0 }
                        contentItem: Item {
                            Glyph { x: 6; anchors.verticalCenter: parent.verticalCenter; side: 16; name: tab.its ? (tab.its.computer ? "device-desktop" : tab.its.bin ? "trash" : tab.its.path === app.home ? "home" : "folder") : "" }
                            Label { anchors { left: parent.left; leftMargin: 30; right: parent.right; rightMargin: 28; verticalCenter: parent.verticalCenter } horizontalAlignment: Text.AlignLeft; text: tab.text; elide: Text.ElideRight; color: tab.on ? win.ink : win.dim }
                        }
                        Tool { anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter } visible: tab.on || tab.hovered; implicitHeight: 28; implicitWidth: 28; glyph: "x"; hint: win.t("close_tab"); onClicked: win.closeTab(tab.index) }
                        TapHandler { acceptedButtons: Qt.MiddleButton; onTapped: win.closeTab(tab.index) }
                        Landing { id: over; anchors.fill: parent; to: tab.its ? tab.its.path : "" }
                        Timer { interval: 650; running: over.containsDrag; onTriggered: bar.now = tab.index }
                        onClicked: bar.now = index
                    }
                }
                Tool { glyph: "plus"; hint: win.t("new_tab"); onClicked: win.openTab("computer:") }
            }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: win.rim; color: win.line }

        // where it is
        RowLayout {
            Layout.fillWidth: true; Layout.margins: 8; Layout.bottomMargin: 4; spacing: 2
            Tool { glyph: "menu-2"; hint: win.t("side"); visible: win.width < 760 || !win.showSide; onClicked: drawer.open() }
            Tool { glyph: "arrow-left"; hint: win.t("back"); enabled: win.page && win.page.back.length > 0; onClicked: win.page.goBack() }
            Tool { glyph: "arrow-right"; hint: win.t("forward"); enabled: win.page && win.page.forth.length > 0; onClicked: win.page.goForth() }
            Tool { glyph: "arrow-up"; hint: win.t("up"); enabled: win.page && win.page.path !== "computer:"; onClicked: win.up() }
            Tool { glyph: "home"; hint: win.t("home") + "  (Alt+Home)"; lit: win.page && win.page.path === app.home; onClicked: win.go(app.home) }
            Rectangle {
                id: trail
                property bool editing: false
                function edit() { editing = true; address.text = win.page.path; address.forceActiveFocus(); address.selectAll() }
                Layout.fillWidth: true; Layout.preferredHeight: 38; Layout.leftMargin: 6; Layout.rightMargin: 6
                radius: win.r(12); color: win.panel; border.width: win.rim; border.color: editing ? win.accent : win.line
                MouseArea { anchors.fill: parent; onClicked: trail.edit() }
                ListView {
                    id: steps
                    visible: !trail.editing
                    anchors { fill: parent; margins: 3 } orientation: ListView.Horizontal; clip: true; interactive: contentWidth > width; onCountChanged: Qt.callLater(positionViewAtEnd)
                    width: parent.width
                    model: {
                        if (!win.page) return []
                        const p = win.page.path
                        if (p.startsWith("computer:/")) return ["computer:", p]
                        if (!p.startsWith("/")) return [p]
                        const all = [], home = app.home, far = win.server(p)
                        let at = p
                        while (at) { all.unshift(at); if (at === home || (far && at === far.path)) return all
                            const part = win.partAt(at)
                            if (part) { const up = win.above(part); return (up === "computer:" ? [up] : ["computer:", up]).concat(all) }
                            if (at === "/") return ["computer:"].concat(all)
                            at = app.parentOf(at) }
                        return all
                    }
                    delegate: Row {
                        id: st
                        required property string modelData
                        required property int index
                        height: steps.height
                        Glyph { visible: st.index > 0; name: "chevron-right"; side: 14; ink: win.dim; anchors.verticalCenter: parent.verticalCenter }
                        Tool { text: win.where(st.modelData); hint: ""; implicitHeight: 32; lit: stepOver.containsDrag; onClicked: win.go(st.modelData); Landing { id: stepOver; anchors.fill: parent; to: st.modelData } }
                    }
                }
                TextField {
                    id: address
                    visible: trail.editing; anchors.fill: parent; leftPadding: 14; verticalAlignment: Text.AlignVCenter; color: win.ink; selectionColor: win.accent; selectedTextColor: win.overAccent; background: null
                    onAccepted: { const to = app.reach(text, win.page.path); if (to) { trail.editing = false; win.go(to); win.page.focusHere() } else { win.sorry(win.t("not_there"), text) } }
                    onActiveFocusChanged: if (!activeFocus) trail.editing = false
                    Keys.onEscapePressed: { trail.editing = false; win.page.focusHere() }
                }
            }
            TextField {
                id: filter
                Layout.preferredWidth: Math.min(230, win.width * 0.26); Layout.preferredHeight: 38
                enabled: win.page && !win.page.screen
                leftPadding: 36; rightPadding: 32; color: win.ink; placeholderText: win.t("filter"); placeholderTextColor: win.dim; selectionColor: win.accent; selectedTextColor: win.overAccent; verticalAlignment: Text.AlignVCenter
                background: Rectangle { radius: win.r(12); color: win.panel; border.width: win.rim; border.color: filter.activeFocus ? win.accent : win.line; Glyph { x: 11; anchors.verticalCenter: parent.verticalCenter; name: "search"; side: 16; ink: win.dim } }
                Tool { visible: filter.text; anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter } implicitWidth: 28; implicitHeight: 28; glyph: "x"; hint: win.t("clear"); onClicked: win.clearFilter() }
                onTextChanged: if (win.folder) { if (win.seeking) { if (!text) win.folder.look("") } else win.folder.filter = text }
                Keys.onEscapePressed: win.clearFilter()
                Keys.onDownPressed: { if (win.folder.count) win.folder.pick(0); win.page.focusHere() }
                onAccepted: if (text) win.folder.look(text, win.folder.within)
            }
            Connections { target: win.folder; function onPathChanged() { filter.text = "" } }
        }

        // what can be done
        RowLayout {
            id: ribbon
            readonly property bool tight: win.width < 980 || !win.named
            Layout.fillWidth: true; Layout.leftMargin: 8; Layout.rightMargin: 8; Layout.bottomMargin: 6; spacing: 2
            Tool { glyph: "plus"; text: win.t("new"); enabled: win.inFolder; onClicked: fresh.popup(this, 0, height + 4) }
            Rectangle { Layout.preferredWidth: win.rim; Layout.preferredHeight: 20; Layout.margins: 6; color: win.line }
            Tool { glyph: "cut"; hint: win.t("cut"); visible: win.has("cut"); enabled: win.many > 0 && win.inFolder; onClicked: win.copy(true) }
            Tool { glyph: "copy"; hint: win.t("copy"); visible: win.has("copy"); enabled: win.many > 0; onClicked: win.copy(false) }
            Tool { glyph: "clipboard"; hint: win.t("paste"); visible: win.has("paste"); enabled: win.inFolder && app.canPaste; onClicked: win.paste() }
            Tool { glyph: "edit"; hint: win.t("rename"); visible: win.has("rename"); enabled: win.many === 1 && win.inFolder; onClicked: win.rename() }
            Tool { glyph: "trash"; hint: win.t("to_trash"); enabled: win.many > 0; visible: win.has("trash") && (!win.page || !win.page.bin); onClicked: win.toTrash() }
            Tool { glyph: "history"; text: win.t("restore"); enabled: win.many > 0; visible: win.page && win.page.bin; onClicked: win.restore() }
            Tool { glyph: "trash-x"; text: win.t("empty_trash"); visible: win.page && win.page.bin; enabled: win.folder && win.folder.count > 0; onClicked: win.erase(true) }
            Rectangle { Layout.preferredWidth: win.rim; Layout.preferredHeight: 20; Layout.margins: 6; color: win.line }
            Tool { glyph: "arrow-back-up"; text: win.t("undo"); visible: win.has("undo"); small: ribbon.tight; hint: work.undoName ? win.t("undo_" + work.undoName) : win.t("undo"); enabled: work.undoName !== "" && !work.busy; onClicked: work.undo() }
            Item { Layout.fillWidth: true }
            Tool { glyph: "arrows-sort"; text: win.t("sort"); visible: win.has("sort"); small: ribbon.tight; enabled: win.page && !win.page.screen; onClicked: order.popup(this, 0, height + 4) }
            Tool { glyph: "layout-grid"; hint: win.t("icons"); lit: !win.lines; visible: win.has("view"); enabled: win.page && !win.page.screen; onClicked: win.lines = false }
            Tool { glyph: "layout-list"; hint: win.t("lines"); lit: win.lines; visible: win.has("view"); enabled: win.page && !win.page.screen; onClicked: win.lines = true }
            Tool { glyph: "layout-columns"; hint: win.t("split") + "  (F3)"; lit: win.other !== null; visible: win.has("split"); onClicked: win.split() }
            Tool { glyph: "info-circle"; text: win.t("details"); small: ribbon.tight; lit: win.showDetails && !win.showSettings; visible: win.has("details") && win.width > 860; enabled: win.page && !win.page.screen; onClicked: { win.showDetails = win.showSettings || !win.showDetails; win.showSettings = false } }
            Tool { hint: win.t("support"); implicitWidth: 38; onClicked: win.support(); contentItem: Item { Image { anchors.centerIn: parent; width: 20; height: 20; sourceSize: Qt.size(40, 40); source: "qrc:/heart.svg" } } }
            Tool { glyph: "settings"; hint: win.t("settings") + "  (Ctrl+,)"; lit: win.showSettings; onClicked: win.settings() }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: win.rim; color: win.line }

        RowLayout {
            Layout.fillWidth: true; Layout.fillHeight: true; spacing: 0
            Side { Layout.preferredWidth: win.sideWidth; Layout.fillHeight: true; visible: win.showSide && win.width >= 760; here: !win.page ? "" : win.page.computer ? "computer:" : win.page.path; onGo: path => win.go(path); onGoNew: path => { if (path) win.openTab(path) } }
            Rectangle { Layout.preferredWidth: win.rim; Layout.fillHeight: true; color: win.line; visible: win.showSide && win.width >= 760 }
            ColumnLayout {
            spacing: 0; visible: win.width >= 760 || !win.showSettings
            Rectangle {
                Layout.fillWidth: true; Layout.preferredHeight: 44; visible: win.page && !win.page.screen && !win.page.bin && filter.text !== ""; color: win.panel
                Row {
                    x: 14; height: parent.height; spacing: 8
                    Label { anchors.verticalCenter: parent.verticalCenter; color: win.dim; text: win.seeking ? (win.folder.reading ? win.t("seeking") : win.folder.count >= 5000 ? win.t("seek_most") : win.folder.count === 1 ? win.t("seek_one") : win.t("seek_many").arg(win.folder.count)) : win.t("seek_here") }
                    Press { anchors.verticalCenter: parent.verticalCenter; visible: !win.seeking; implicitHeight: 32; glyph: "search"; text: win.t("seek_inside") + "  (Enter)"; onClicked: win.folder.look(filter.text, win.folder.within) }
                    Press { anchors.verticalCenter: parent.verticalCenter; visible: win.seeking; implicitHeight: 32; main: win.folder && win.folder.within; text: win.t("seek_files"); onClicked: win.folder.look(filter.text, !win.folder.within) }
                }
                Tool { anchors { right: parent.right; rightMargin: 8; verticalCenter: parent.verticalCenter } glyph: "x"; hint: win.t("close"); onClicked: win.clearFilter() }
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: win.line }
            }
            Item {
                Layout.fillWidth: true; Layout.fillHeight: true
                Repeater {
                    id: pages
                    model: tabs
                    Item {
                        id: pair
                        required property int index
                        required property string start
                        readonly property Place now: second && two.item ? two.item : one
                        readonly property Place other: two.item ? (second ? one : two.item) : null
                        property bool second: false     // which side is in use
                        readonly property bool both: width >= 620
                        function menu(place, onItem) { if (place.bin) (onItem ? binMenu : null)?.popup(); else if (onItem) itemMenu.popup(); else folderMenu.popup() }
                        function split() { if (two.active) { if (second) { const to = two.item.path; second = false; one.go(to) } two.active = false } else { two.active = true; two.item.go(one.path); second = true } Qt.callLater(() => now.focusHere()) }
                        anchors.fill: parent; visible: bar.now === index; enabled: visible
                        Component.onCompleted: one.go(start)
                        Place { id: one; width: !two.active ? parent.width : pair.both ? Math.floor(parent.width / 2) : pair.second ? 0 : parent.width; height: parent.height; visible: width > 0; onMenu: onItem => pair.menu(one, onItem); onActiveFocusChanged: if (activeFocus) pair.second = false; onTouched: pair.second = false }
                        Rectangle { visible: two.active && pair.both; x: one.width; width: win.rim; height: parent.height; color: win.line }
                        Loader {
                            id: two
                            active: false; x: pair.both ? one.width + win.rim : 0; width: pair.both ? parent.width - x : pair.second ? parent.width : 0; height: parent.height; visible: width > 0
                            sourceComponent: Place { onMenu: onItem => pair.menu(this, onItem); onActiveFocusChanged: if (activeFocus) pair.second = true; onTouched: pair.second = true }
                        }
                        Rectangle { visible: two.active && pair.both; x: pair.second ? two.x : 0; width: pair.second ? two.width : one.width; height: 2; color: win.accent }
                    }
                }
                Tasks { anchors { right: parent.right; bottom: parent.bottom; margins: 14 } }
                Rectangle {
                    id: toast
                    function say(text) { words.text = text; opacity = 1; gone.restart() }
                    anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 18 }
                    width: words.implicitWidth + 32; height: 40; radius: win.r(14); color: win.panel; border.width: win.rim; border.color: win.line; opacity: 0; visible: opacity > 0
                    Behavior on opacity { NumberAnimation { duration: 160 } }
                    Timer { id: gone; interval: 3000; onTriggered: toast.opacity = 0 }
                    Label { id: words; anchors.centerIn: parent; color: win.ink }
                }
            }
            }
            Rectangle { Layout.preferredWidth: win.rim; Layout.fillHeight: true; color: win.line; visible: info.visible }
            Flickable {
                id: info
                readonly property var it: { if (!win.folder || win.page.screen) return null; win.folder.selectedSize; win.folder.count; const i = win.folder.current; return win.many === 1 && i >= 0 ? win.folder.at(i) : null }
                readonly property var more: it ? app.details(it.path) : ({})
                visible: !win.showSettings && win.showDetails && win.width > 860 && win.page && !win.page.screen
                Layout.preferredWidth: 256; Layout.fillHeight: true; contentHeight: facts.height + 32; clip: true
                Column {
                    id: facts
                    x: 16; y: 16; width: parent.width - 32; spacing: 12
                    Item {
                        width: parent.width; height: 150
                        Image { anchors.fill: parent; fillMode: Image.PreserveAspectFit; visible: big.status !== Image.Ready; sourceSize: Qt.size(192, 192); source: "image://icon/" + skin.turn + "/" + (info.it ? info.it.icon : win.many > 1 ? "folder" : win.page && win.page.bin ? "user-trash" : "folder-open,folder"); anchors.margins: 24 }
                        Image { id: big; anchors.fill: parent; fillMode: Image.PreserveAspectFit; asynchronous: true; autoTransform: true; sourceSize: Qt.size(448, 448); source: win.thumbs && info.it && info.it.picture ? app.url(info.it.path) : "" }
                    }
                    Label { width: parent.width; wrapMode: Text.WrapAtWordBoundaryOrAnywhere; color: win.ink; font.pixelSize: win.px(15); font.weight: Font.Medium; textFormat: Text.PlainText; text: info.it ? info.it.name : win.many > 1 ? win.t("chosen_many").arg(win.many) : win.page ? win.where(win.page.path) : "" }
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
                            Label { text: parent.modelData[0]; color: win.dim; font.pixelSize: win.px(12) }
                            Label { width: parent.width; wrapMode: Text.WrapAtWordBoundaryOrAnywhere; horizontalAlignment: Text.AlignLeft; text: parent.modelData[1] === undefined ? "" : parent.modelData[1]; color: win.ink; textFormat: Text.PlainText }
                        }
                    }
                }
            }
            Loader { active: win.showSettings; visible: active; source: "Settings.qml"; Layout.fillHeight: true; Layout.fillWidth: win.width < 760; Layout.preferredWidth: win.width < 760 ? win.width : Math.max(350, Math.min(420, win.width * 0.34)); onLoaded: item.forceActiveFocus() }
        }
        Rectangle { Layout.fillWidth: true; Layout.preferredHeight: win.rim; color: win.line; visible: win.showStatus }

        // how many
        RowLayout {
            Layout.fillWidth: true; Layout.preferredHeight: 34; visible: win.showStatus; Layout.leftMargin: 18; Layout.rightMargin: 14; spacing: 12
            Label { color: win.dim; font.pixelSize: win.px(12); Layout.fillWidth: true; elide: Text.ElideRight; text: !win.folder || win.page.screen ? "" : (win.folder.count === 1 ? win.t("one_item") : win.t("many_items").arg(win.folder.count)) + (win.many ? "  ·  " + (win.many === 1 ? win.t("chosen_one") : win.t("chosen_many").arg(win.many)) + (win.folder.selectedSize ? "  ·  " + app.size(win.folder.selectedSize) : "") : "") }
            Slider {
                id: slide
                visible: win.page && !win.page.screen && !win.lines; from: 40; to: 176; stepSize: 8; value: win.zoom; onMoved: win.zoom = value; focusPolicy: Qt.NoFocus
                Layout.preferredWidth: 130; Layout.preferredHeight: 24
                background: Rectangle { x: 8; y: 11; width: slide.width - 16; height: 3; radius: 2; color: win.soft; Rectangle { width: parent.width * slide.position; height: 3; radius: 2; color: win.accent } }
                handle: Rectangle { x: 8 + slide.position * (slide.width - 16) - 7; y: 5; width: 14; height: 14; radius: 7; color: win.ink }
            }
        }
    }

    Drawer { id: drawer; width: 250; height: win.height; background: Rectangle { color: win.panel; Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: win.line } } Side { anchors.fill: parent; here: !win.page ? "" : win.page.computer ? "computer:" : win.page.path; onGo: path => { drawer.close(); win.go(path) } } }
    Sheet { id: sheet }
    Chooser { id: chooser }
    Join { id: join }
    function connectServer(one) { join.ask(one) }
    Connections { target: servers; function onLeft(path) { for (let i = 0; i < pages.count; i++) { const it = pages.itemAt(i); for (const p of [it.now, it.other]) if (p && (p.path + "/").startsWith(path + "/")) p.go(app.home) } } }
    Glance { id: glance }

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
        Choice { glyph: "external-link"; text: win.t("open_with"); visible: win.many > 0 && !itemMenu.it.dir; onTriggered: win.openWith(win.chosen_()) }
        Choice { glyph: "eye"; text: win.t("peek"); keys: win.t("space"); visible: win.many === 1; onTriggered: win.peek() }
        Choice { glyph: "folder"; text: win.t("show_in"); visible: win.seeking && win.many === 1; onTriggered: win.showIn(itemMenu.it.path || win.chosen_()[0]) }
        Choice { glyph: "copy"; text: win.t("copy_other"); visible: win.other !== null && !win.other.screen && !win.other.bin; onTriggered: win.toOther(false) }
        Choice { glyph: "arrows-exchange"; text: win.t("move_other"); visible: win.other !== null && !win.other.screen && !win.other.bin; onTriggered: win.toOther(true) }
        Choice { glyph: "plus"; text: win.t("open_tab"); visible: !!itemMenu.it.dir; onTriggered: win.openTab(itemMenu.it.path || win.chosen_()[0]) }
        Choice { glyph: "clipboard"; text: win.t("copy_place"); onTriggered: win.copyPlace() }
        Choice { glyph: "info-circle"; text: win.t("details"); keys: "Alt+Enter"; onTriggered: win.showDetails = true }
        Split {}
        Choice { glyph: "trash"; text: win.t("to_trash"); keys: "Del"; onTriggered: win.toTrash() }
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
        id: dropMenu
        property var what: []
        property string to
        Choice { glyph: "arrows-exchange"; text: win.t("move_here"); keys: "Shift"; onTriggered: work.move(dropMenu.what, dropMenu.to) }
        Choice { glyph: "copy"; text: win.t("copy_here"); keys: "Ctrl"; onTriggered: work.copy(dropMenu.what, dropMenu.to) }
        Split {}
        Choice { glyph: "x"; text: win.t("cancel"); keys: "Esc" }
    }
    Panel {
        id: binMenu
        Choice { glyph: "history"; text: win.t("restore"); onTriggered: win.restore() }
        Split {}
        Choice { glyph: "trash-x"; text: win.t("erase_forever"); danger: true; onTriggered: win.erase() }
    }
}
