import QtQuick
import QtQuick.Controls

/** The settings, on the side: the window itself is what shows how it is getting. The same shape as the panel of TuxStyle. */
FocusScope {
    id: me
    readonly property var look: skin.look
    readonly property var plain: skin.plain
    property string tab: { const w = app.setting("settingsTab", "colours"); return tabs.some(x => x[0] === w) ? w : "colours" }
    property var spots: { const w = {}; w[tab] = app.setting("settingsPart", ""); return w }     // the part that is seen in each tab
    readonly property var tabs: [["colours", "palette"], ["icons", "folder"], ["window", "device-desktop"], ["text", "typography"], ["layout", "layout-dashboard"], ["use", "adjustments-horizontal"], ["about", "info-circle"]]
    readonly property var parts: ({colours: ["mode", "main", "accent"], icons: ["folder", "curve", "border", "lines"], window: ["ground", "border", "curve"], text: ["font", "ink"], layout: ["show", "buttons"], use: ["files", "language", "keys"], about: ["program", "tuxstyle", "restore"]})
    readonly property string part: parts[tab].indexOf(spots[tab]) < 0 ? parts[tab][0] : spots[tab]
    onTabChanged: app.keep("settingsTab", tab)
    onPartChanged: app.keep("settingsPart", part)
    function open(t) { if (t !== tab) { tab = t; roll.contentY = 0 } }
    function show(p) { const s = Object.assign({}, spots); s[tab] = p; spots = s; roll.contentY = 0 }
    function set(key, value) { const w = {}; w[key] = value; skin.change(w) }
    Keys.onEscapePressed: win.settings()

    property string tongue: app.setting("language", "")

    /** The bars, the colours and the choices of the look, by the name of what they change. */
    component LookBar: Bar { property string of; value: me.look[of]; plain: me.plain[of]; onMoved: v => me.set(of, v) }
    component LookColour: Colour { property string of; value: me.look[of]; onPicked: v => me.set(of, v) }
    component Switch_: Card {
        id: sw
        property bool on
        property string text
        signal toggled(bool on)
        Item { width: parent.width; height: Math.max(30, said.height); Label { id: said; anchors.verticalCenter: parent.verticalCenter; width: parent.width - 60; wrapMode: Text.Wrap; text: sw.text; color: win.ink; font.pixelSize: win.px(15); font.weight: Font.DemiBold } Toggle { anchors { right: parent.right; verticalCenter: parent.verticalCenter } checked: sw.on; onToggled: sw.toggled(checked); Accessible.name: sw.text } }
    }
    component Pile: Column { spacing: 10; width: parent ? parent.width : 0 }
    readonly property var asIcons: ["auto", win.t("as_icons")]

    readonly property var pages: ({
        "colours.mode": pMode, "colours.main": pMain, "colours.accent": pAccent, "icons.folder": pFolder, "icons.curve": pIconCurve, "icons.border": pIconBorder, "icons.lines": pLines,
        "window.ground": pGround, "window.border": pBorder, "window.curve": pCurve, "text.font": pFont, "text.ink": pInk, "layout.show": pShow, "layout.buttons": pButtons,
        "use.files": pFiles, "use.language": pLanguage, "use.keys": pKeys, "about.program": pAbout, "about.tuxstyle": pTuxStyle, "about.restore": pRestore })

    // ---- colours
    Component { id: pMode; Pile {
        Card { title: win.t("filling"); Words { options: ["colorful", "dark", "light"].map(b => [b, win.t(b === "colorful" ? "colourful" : b), "image://icon/" + skin.turn + "/folder@" + b]); value: me.look.base; onPicked: b => skin.change({base: b, icons: "ours", scheme: b === "colorful" ? "" : b, border: me.look.border[0] === "#" ? me.look.border : b === "colorful" ? "" : "auto"}) } }
        Card { title: win.t("scheme"); Words { options: [["", win.t("as_system")], ["dark", win.t("dark")], ["light", win.t("light")]]; value: me.look.scheme; onPicked: v => me.set("scheme", v) } }
    } }
    Component { id: pMain; LookColour { of: "tint"; title: win.t("main_colour"); words: [["", win.t("original")]]; note: win.t("main_note") } }
    Component { id: pAccent; LookColour { of: "accent"; title: win.t("accent"); words: [me.asIcons, ["", win.t("as_system")]]; note: win.t("accent_note") } }

    // ---- icons
    Component { id: pFolder; Pile {
        Card { Row { spacing: (parent.width - 6 * 44) / 5; Repeater { model: ["folder", "folder-pictures", "text-plain", "application-pdf", "application-zip", "audio-mpeg"]; Image { required property string modelData; width: 44; height: 44; sourceSize: Qt.size(88, 88); source: "image://icon/" + skin.turn + "/" + modelData } } } }
        Card { title: win.t("drawings"); Words { options: [["ours", win.t("ours")], ["system", win.t("from_system")]]; value: me.look.icons; onPicked: v => me.set("icons", v) } }
        LookColour { enabled: me.look.icons === "ours"; of: me.look.tint ? "tint" : "folder"; title: win.t("folder_colour"); words: me.look.tint ? [["", win.t("original")]] : [] }
        Bar { title: win.t("icon_size"); from: 40; to: 176; step: 8; unit: " px"; plain: 72; value: win.zoom; onMoved: v => win.zoom = v }
        LookBar { enabled: me.look.icons === "ours"; of: "icons_o"; title: win.t("icon_opacity"); from: 0; to: 100; step: 5; unit: "%"; plainWord: win.t("opaque") }
    } }
    Component { id: pIconCurve; LookBar { enabled: me.look.icons === "ours"; of: "icons_r"; title: win.t("icon_curve"); from: 0; to: 200; step: 5; unit: "%" } }
    Component { id: pIconBorder; Pile { enabled: me.look.icons === "ours"
        LookColour { of: "border"; title: win.t("icon_edge"); words: [["", win.t("none")], ["auto", win.t("each_own")]] }
        LookBar { visible: me.look.border !== ""; of: "width"; title: win.t("thickness"); from: 0.6; to: 3; step: 0.1 }
    } }
    Component { id: pLines; Pile {
        LookColour { of: "lines_c"; title: win.t("lines_c"); words: [["", win.t("as_text")], me.asIcons] }
        LookColour { of: "glyph"; title: win.t("glyph_colour"); words: [["", win.t("same_outline")], me.asIcons] }
        LookBar { of: "lines_w"; title: win.t("thickness"); from: 1.4; to: 4; step: 0.1 }
        LookBar { of: "lines_s"; title: win.t("size"); from: 60; to: 130; step: 5; unit: "%" }
    } }

    // ---- window
    Component { id: pGround; Pile {
        LookBar { of: "air"; title: win.t("air"); from: 0; to: 100; step: 1; unit: "%"; plainWord: win.t("opaque"); note: win.t("air_note") }
        LookBar {
            visible: haze.kind !== "plain"; enabled: haze.kind === "strength"; of: "haze"; title: win.t("haze"); from: 0; to: 100; step: 1; unit: "%"; plainWord: win.t("none_f"); note: haze.kind ? "" : win.t("haze_missing")
            onMoved: v => skin.change(v > 0 && me.look.air === 100 && me.look.glass === 100 ? {haze: v, air: 70} : {haze: v})   // it is only seen where the light goes through
        }
        Switch_ { visible: haze.kind === "plain"; text: win.t("haze"); note: win.t("haze_plain"); on: me.look.haze > 0; onToggled: on => skin.change(on && me.look.air === 100 && me.look.glass === 100 ? {haze: 100, air: 70} : {haze: on ? 100 : 0}) }
        LookBar { of: "glass"; title: win.t("glass"); from: 30; to: 100; step: 1; unit: "%"; plainWord: win.t("opaque"); note: win.t("glass_note") }
        LookColour { of: "paper"; title: win.t("ground"); words: [["", win.t("plain")], me.asIcons] }
    } }
    Component { id: pBorder; Pile {
        LookBar { of: "rim"; title: win.t("edge_w"); from: 0; to: 6; step: 0.5; unit: " px" }
        LookColour { of: "line"; title: win.t("edge_colour"); words: [["", win.t("plain")], me.asIcons] }
        LookBar { of: "line_o"; title: win.t("edge_o"); from: 0; to: 100; step: 1; unit: "%" }
    } }
    Component { id: pCurve; LookBar { of: "curve"; title: win.t("curve"); from: 0; to: 28; step: 1; unit: " px" } }

    // ---- text
    Component { id: pFont; Pile {
        Card {
            title: win.t("font"); now: me.look.font || win.t("as_system"); back: me.look.font ? win.t("standard") : ""; onUndone: me.set("font", "")
            TextField { id: seek; width: parent.width; height: 38; leftPadding: 36; color: win.ink; placeholderText: win.t("find_font"); placeholderTextColor: win.dim; background: Rectangle { radius: win.r(11); color: win.sheetColour; border.width: 1; border.color: seek.activeFocus ? win.accent : win.edgeLine; Glyph { x: 11; anchors.verticalCenter: parent.verticalCenter; name: "search"; side: 16; ink: win.dim } } }
            ListView {
                width: parent.width; height: 226; clip: true; model: Qt.fontFamilies().filter(f => f.toLowerCase().indexOf(seek.text.toLowerCase()) >= 0); ScrollBar.vertical: ScrollBar {}
                delegate: ItemDelegate { id: f; required property string modelData; width: ListView.view.width; height: 38; hoverEnabled: true; background: Rectangle { radius: win.r(10); color: me.look.font === f.modelData ? win.chosen : f.hovered ? win.press : "transparent" } contentItem: Label { text: f.modelData; font.family: f.modelData; color: win.ink; elide: Text.ElideRight; verticalAlignment: Text.AlignVCenter } onClicked: me.set("font", modelData) }
            }
        }
        Bar { title: win.t("font_size"); from: 7; to: 20; step: 0.5; unit: " pt"; plain: Qt.application.font.pointSize; value: me.look.font_s || plain; plainWord: win.t("as_system"); onMoved: v => me.set("font_s", v === plain ? 0 : v) }
    } }
    Component { id: pInk; Pile {
        LookColour { of: "ink"; title: win.t("ink"); words: [["", win.t("plain")], me.asIcons] }
        LookBar { of: "tx_o"; title: win.t("opacity"); from: 40; to: 100; step: 1; unit: "%"; plainWord: win.t("opaque") }
    } }

    // ---- where things are
    Component { id: pShow; Pile {
        Card { title: win.t("show_as"); Words { options: [[false, win.t("icons"), "layout-grid"], [true, win.t("lines"), "layout-list"]]; value: win.lines; onPicked: v => win.lines = v } }
        Switch_ { text: win.t("side_column"); on: win.showSide; onToggled: on => win.showSide = on }
        Bar { visible: win.showSide; title: win.t("side_width"); from: 160; to: 340; step: 4; unit: " px"; plain: 212; value: win.sideWidth; onMoved: v => win.sideWidth = v }
        Switch_ { text: win.t("details_panel"); on: win.showDetails; onToggled: on => win.showDetails = on; note: win.t("details_note") }
        Switch_ { text: win.t("status_bar"); on: win.showStatus; onToggled: on => win.showStatus = on }
    } }
    Component { id: pButtons; Pile {
        Switch_ { text: win.t("button_words"); on: win.named; onToggled: on => win.named = on }
        Repeater {
            model: [["cut", "cut", "cut"], ["copy", "copy", "copy"], ["paste", "clipboard", "paste"], ["rename", "edit", "rename"], ["trash", "trash", "trash"], ["undo", "arrow-back-up", "undo"], ["sort", "arrows-sort", "sort"], ["view", "layout-grid", "show_as"], ["split", "layout-columns", "split"], ["details", "info-circle", "details"]]
            Rectangle {
                required property var modelData
                width: parent.width; height: 50; radius: win.r(14); color: win.card
                Glyph { x: 16; anchors.verticalCenter: parent.verticalCenter; name: parent.modelData[1]; side: 20 }
                Label { x: 50; anchors.verticalCenter: parent.verticalCenter; text: win.t(parent.modelData[2]); color: win.ink }
                Toggle { anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter } checked: win.has(parent.modelData[0]); onToggled: win.setTool(parent.modelData[0], checked); Accessible.name: win.t(parent.modelData[2]) }
            }
        }
    } }

    // ---- how it works
    Component { id: pFiles; Pile {
        Card { title: win.t("opens_in"); Words { options: [["computer", win.t("computer")], ["home", win.t("home")], ["last", win.t("last_place")]]; value: win.first; onPicked: v => win.first = v } }
        Card { title: win.t("click_opens"); Words { options: [[false, win.t("two_clicks")], [true, win.t("one_click")]]; value: win.oneClick; onPicked: v => win.oneClick = v } }
        Switch_ { text: win.t("thumbs"); on: win.thumbs; onToggled: on => win.thumbs = on }
        Switch_ { text: win.t("show_hidden"); on: win.showHidden; onToggled: on => win.showHidden = on }
        Switch_ { text: win.t("ask_trash"); on: win.askTrash; onToggled: on => win.askTrash = on }
    } }
    Component { id: pLanguage; Card { title: win.t("language"); Words { options: [["", win.t("as_system")]].concat(Object.keys(app.languages).map(k => [k, app.languages[k]])); value: me.tongue; onPicked: v => { me.tongue = v; app.speak(v) } } } }
    Component { id: pKeys; Card {
        Repeater {
            model: [["Ctrl+C", "copy"], ["Ctrl+X", "cut"], ["Ctrl+V", "paste"], ["Ctrl+Z", "undo"], ["Del", "to_trash"], ["Shift+Del", "erase_forever"], ["F2", "rename"], ["Ctrl+Shift+N", "new_folder"], ["Ctrl+T", "new_tab"], ["Ctrl+W", "close_tab"], ["Ctrl+Tab", "next_tab"], ["Alt+←", "back"], ["Alt+→", "forward"], ["Alt+↑", "up"], ["Alt+Home", "home"], ["Ctrl+L", "write_path"], ["Ctrl+F", "filter"], ["Ctrl+A", "choose_all"], ["Ctrl+H", "show_hidden"], ["Ctrl+1", "icons"], ["Ctrl+2", "lines"], ["Ctrl +/−", "icon_size"], [win.t("space"), "peek"], ["Alt+Enter", "details"], ["F3", "split"], ["F6", "other_side"], ["F4", "terminal"], ["F5", "refresh"], ["Ctrl+,", "settings"]]
            Item {
                required property var modelData
                width: parent.width; height: 26
                Label { anchors.verticalCenter: parent.verticalCenter; width: parent.width - key.width - 12; elide: Text.ElideRight; text: win.t(parent.modelData[1]); color: win.ink }
                Rectangle { id: key; anchors { right: parent.right; verticalCenter: parent.verticalCenter } width: kt.implicitWidth + 18; height: 26; radius: win.r(8); color: win.sheetColour; border.width: 1; border.color: win.edgeLine; Label { id: kt; anchors.centerIn: parent; text: parent.parent.modelData[0]; color: win.dim; font.pixelSize: win.px(12) } }
            }
        }
    } }

    // ---- about
    Component { id: pAbout; Pile {
        Card {
            Row { spacing: 14; Image { width: 64; height: 64; sourceSize: Qt.size(128, 128); source: "image://icon/" + skin.turn + "/folder" } Column { anchors.verticalCenter: parent.verticalCenter; spacing: 2; Label { text: "TuxFiles"; color: win.ink; font.pixelSize: win.px(20); font.weight: Font.DemiBold } Label { text: win.t("version").arg(app.version); color: win.dim } } }
            Label { width: parent.width; text: win.t("about_note"); color: win.ink; wrapMode: Text.Wrap; lineHeight: 1.2 }
        }
        Card {
            border.color: win.mix(win.card, "#ff4a3d", 0.4)
            gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: win.mix(win.card, "#ff4a3d", 0.2) } GradientStop { position: 0.75; color: win.card } }
            Item {
                width: parent.width; height: Math.max(38, words.height)
                Image { id: heart; anchors.verticalCenter: parent.verticalCenter; width: 28; height: 28; sourceSize: Qt.size(56, 56); source: "qrc:/heart.svg" }
                Column {
                    id: words
                    anchors { left: heart.right; leftMargin: 12; right: give.left; rightMargin: 12; verticalCenter: parent.verticalCenter } spacing: 2
                    Label { width: parent.width; text: win.t("support"); color: win.ink; font.pixelSize: win.px(15); font.weight: Font.DemiBold; wrapMode: Text.Wrap }
                    Label { width: parent.width; text: win.t("support_note"); color: win.dim; font.pixelSize: win.px(12); wrapMode: Text.Wrap }
                }
                Press {
                    id: give
                    anchors { right: parent.right; verticalCenter: parent.verticalCenter } text: win.t("support_yes"); implicitWidth: said.implicitWidth + 32; onClicked: win.support()
                    background: Rectangle { radius: win.r(11); color: "#ff4a3d"; opacity: give.hovered ? 0.88 : 1; border.width: give.activeFocus ? 1 : 0; border.color: win.ink }
                    contentItem: Label { id: said; text: give.text; color: "#240503"; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }
        Switch_ { visible: newcomer.own; text: win.t("by_itself"); on: newcomer.on; onToggled: on => newcomer.on = on }
        Card {
            id: renewal
            readonly property bool busy: ["looking", "downloading", "installing"].indexOf(newcomer.state) >= 0
            readonly property string say: ({latest: win.t("latest"), ready: win.t("newer").arg(newcomer.version), page: win.t("newer").arg(newcomer.version), done: win.t("next_time").arg(newcomer.version), failed: win.t("look_failed")})[newcomer.state] || ""
            title: win.t("updates"); note: say
            Press { visible: newcomer.state !== "done"; main: true; glyph: newcomer.state === "ready" ? "download" : newcomer.state === "page" ? "world" : "refresh"; enabled: !renewal.busy
                text: newcomer.state === "looking" ? win.t("looking") : renewal.busy ? win.t("installing") : newcomer.state === "ready" ? win.t("install") : newcomer.state === "page" ? win.t("open_page") : win.t("look_update")
                onClicked: newcomer.state === "ready" ? newcomer.install() : newcomer.state === "page" ? app.web("https://github.com/ramosbiro/tuxfiles/releases/latest") : newcomer.look() }
        }
        Card {
            Press { width: parent.width; glyph: "world"; text: win.t("code"); onClicked: app.web("https://github.com/ramosbiro/tuxfiles") }
            Press { width: parent.width; glyph: "bug"; text: win.t("report"); onClicked: app.web("https://github.com/ramosbiro/tuxfiles/issues/new") }
        }
        Card { Repeater { model: [["made_by", "Leandro Ramos"], ["licence", "GPL-3.0-or-later"], ["drawn_by", win.t("drawn_note")], ["built_with", "Qt " + app.qt]]; Column { required property var modelData; width: parent.width; spacing: 1; Label { text: win.t(parent.modelData[0]); color: win.dim; font.pixelSize: win.px(12) } Label { width: parent.width; wrapMode: Text.Wrap; text: parent.modelData[1]; color: win.ink } } } }
        Card { title: win.t("family"); Flow { width: parent.width; spacing: 8; Repeater { model: ["TuxKeys", "TuxStyle", "TuxVolt", "TuxJoy", "TuxGrid"]; Press { required property string modelData; text: modelData; implicitHeight: 36; onClicked: app.web("https://ramosbiro.github.io/" + modelData.toLowerCase() + "/") } } } }
    } }
    Component { id: pTuxStyle; Pile {
        Card {
            title: "TuxStyle"; note: win.t("tuxstyle_what")
            Press { visible: !skin.installed && !skin.installing; width: parent.width; main: true; glyph: "download"; text: win.t("get"); onClicked: win.getTuxStyle() }
            Press { visible: skin.installed; width: parent.width; main: true; glyph: "external-link"; text: win.t("open_tuxstyle"); onClicked: skin.open() }
            Press { width: parent.width; glyph: "world"; text: win.t("know_tuxstyle"); onClicked: app.web("https://ramosbiro.github.io/tuxstyle/") }
        }
        Card { visible: skin.installed; title: win.t("whose_look"); note: skin.follows ? win.t("follows_note").arg(skin.mode || "TuxStyle") : skin.worn ? win.t("own_note") : win.t("not_worn_note"); Words { enabled: skin.worn; options: [[true, win.t("follow_tuxstyle")], [false, win.t("own_look")]]; value: skin.follows; onPicked: v => skin.follows = v } }
    } }
    Component { id: pRestore; Card { title: win.t("restore_all"); note: win.t("restore_all_note"); Press { width: parent.width; glyph: "history"; text: win.t("restore_all"); onClicked: win.ask({title: win.t("restore_all") + "?", body: win.t("restore_all_note"), answers: [{text: win.t("restore_all"), main: true, act: () => { win.restoreAll(); me.tongue = "" }}, {text: win.t("cancel")}]}) } } }

    // ---- the panel: the tabs are joined to the sheet below them, one line goes around both
    readonly property int at: tabs.findIndex(x => x[0] === tab)
    Row {
        id: heads
        x: 12; y: 10; width: parent.width - 24; z: 1
        Repeater {
            model: me.tabs
            AbstractButton {
                id: h
                required property var modelData
                required property int index
                readonly property bool on: me.at === index
                width: heads.width / me.tabs.length; height: 58; hoverEnabled: true; Accessible.role: Accessible.PageTab; Accessible.name: win.t("s_" + modelData[0])
                background: Rectangle { visible: !h.on && h.hovered; radius: win.r(12); color: win.over; anchors { fill: parent; bottomMargin: 6 } }
                contentItem: Item {
                    Glyph { anchors.horizontalCenter: parent.horizontalCenter; y: 9; side: 20; name: h.modelData[1] }
                    Label { y: 34; width: parent.width - 2; x: 1; horizontalAlignment: Text.AlignHCenter; elide: Text.ElideRight; text: win.t("s_" + h.modelData[0]); font.pixelSize: win.px(11); font.weight: h.on ? Font.DemiBold : Font.Normal; color: h.on || h.hovered ? win.ink : win.dim }
                }
                ToolTip.visible: hovered && ToolTip.text; ToolTip.delay: 700; ToolTip.text: ""
                onClicked: me.open(modelData[0])
                Keys.onRightPressed: me.open(me.tabs[(me.at + 1) % me.tabs.length][0])
                Keys.onLeftPressed: me.open(me.tabs[(me.at + me.tabs.length - 1) % me.tabs.length][0])
            }
        }
    }
    Canvas {
        id: outline
        anchors { fill: parent; leftMargin: 12; rightMargin: 12; topMargin: 10; bottomMargin: 12 }
        readonly property var seen: [me.at, "" + win.accent, "" + win.sheetColour, win.r(14), width, height]
        onSeenChanged: requestPaint()
        onPaint: {
            const x = getContext("2d"), top = 57.5, w = width - 1, h = height - 0.5, r = Math.min(win.r(14), 16), one = width / me.tabs.length, a = Math.max(0.5, me.at * one), b = Math.min(w, (me.at + 1) * one), foot = Math.min(11, r)
            x.reset(); x.beginPath(); x.moveTo(a, top - foot)
            x.lineTo(a, 0.5 + r); x.arcTo(a, 0.5, a + r, 0.5, r); x.lineTo(b - r, 0.5); x.arcTo(b, 0.5, b, 0.5 + r, r)
            if (me.at < me.tabs.length - 1) { x.lineTo(b, top - foot); x.arcTo(b, top, b + foot, top, foot); x.lineTo(w - r, top); x.arcTo(w, top, w, top + r, r) }
            x.lineTo(w, h - r); x.arcTo(w, h, w - r, h, r); x.lineTo(0.5 + r, h); x.arcTo(0.5, h, 0.5, h - r, r)
            if (me.at > 0) { x.lineTo(0.5, top + r); x.arcTo(0.5, top, 0.5 + r, top, r); x.lineTo(a - foot, top); x.arcTo(a, top, a, top - foot, foot) }
            x.closePath(); x.fillStyle = "" + win.sheetColour; x.fill(); x.lineWidth = 1; x.strokeStyle = "" + win.mix(win.ground, win.accent, 0.75); x.stroke()
        }
    }
    Item {
        anchors { fill: outline; topMargin: 58; leftMargin: 12; rightMargin: 12 }
        Item {
            id: title
            y: 10; width: parent.width; height: 38
            Glyph { id: tg; x: 4; anchors.verticalCenter: parent.verticalCenter; side: 24; name: me.tabs[me.at][1] }
            Label { x: 40; anchors.verticalCenter: parent.verticalCenter; width: acts.x - x - 6; elide: Text.ElideRight; horizontalAlignment: Text.AlignLeft; text: win.t("s_" + me.tab); color: win.ink; font.pixelSize: win.px(19); font.weight: Font.DemiBold }
            Row { id: acts; anchors { right: parent.right; verticalCenter: parent.verticalCenter } spacing: 2
                Tool { glyph: "arrow-back-up"; hint: win.t("undo"); enabled: skin.canUndo; onClicked: skin.undo() }
                Tool { glyph: "arrow-forward-up"; hint: win.t("redo"); enabled: skin.canRedo; onClicked: skin.redo() }
                Tool { glyph: "x"; hint: win.t("close"); onClicked: win.settings() }
            }
        }
        Rectangle {
            id: strip
            anchors { top: title.bottom; topMargin: 8 } width: parent.width; height: 46; radius: win.r(14); color: win.ground
            Row {
                x: 4; y: 4; width: parent.width - 8; height: 38; spacing: 4
                Repeater {
                    model: me.parts[me.tab]
                    AbstractButton {
                        id: p
                        required property string modelData
                        readonly property bool on: me.part === modelData
                        width: (parent.width - 4 * (me.parts[me.tab].length - 1)) / me.parts[me.tab].length; height: 38; hoverEnabled: true
                        background: Rectangle { radius: win.r(11); color: p.on ? win.mix(win.ground, win.accent, 0.22) : "transparent"; border.width: p.on ? 1 : 0; border.color: win.accent }
                        contentItem: Label { text: win.t("p_" + p.modelData); color: p.on || p.hovered ? win.ink : win.dim; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; elide: Text.ElideRight; font.pixelSize: win.px(14) }
                        onClicked: me.show(modelData)
                    }
                }
            }
        }
        Flickable {
            id: roll
            anchors { top: strip.bottom; topMargin: 10; bottom: foot.top } width: parent.width; contentHeight: what.height + 12; clip: true; boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded; width: 6; x: roll.width + 3; parent: roll.parent; y: roll.y; height: roll.height }
            Loader { id: what; width: parent.width; sourceComponent: me.pages[me.tab + "." + me.part] }
        }
        // whose look it is, always in sight
        Item {
            id: foot
            readonly property bool wanted: me.tab !== "about" && me.tab !== "use" && me.tab !== "layout"
            anchors { bottom: parent.bottom; bottomMargin: 10 } width: parent.width; height: skin.installing ? 58 : wanted ? 52 : 0; visible: height > 0
            Rectangle { width: parent.width; height: 1; color: win.edgeLine }
            Column {
                visible: skin.installing !== ""; y: 12; width: parent.width; spacing: 10
                Label { text: win.t("getting_" + (skin.installing || "look")); color: win.ink }
                Rectangle { width: parent.width; height: 6; radius: 3; color: win.soft; Rectangle { width: Math.max(6, parent.width * (skin.installing === "install" ? 1 : skin.part)); height: 6; radius: 3; color: win.accent } }
            }
            Label { visible: !skin.installing && !skin.worn; anchors { verticalCenter: parent.verticalCenter; verticalCenterOffset: 5 } width: parent.width - gt.width - 10; wrapMode: Text.Wrap; maximumLineCount: 2; elide: Text.ElideRight; text: win.t(skin.installed ? "foot_open" : "foot_get"); color: win.dim; font.pixelSize: win.px(12) }
            Press { id: gt; visible: !skin.installing && !skin.worn; anchors { right: parent.right; verticalCenter: parent.verticalCenter; verticalCenterOffset: 5 } implicitHeight: 36; text: win.t(skin.installed ? "open_tuxstyle" : "get"); onClicked: skin.installed ? skin.open() : win.getTuxStyle() }
            Words { visible: !skin.installing && skin.worn; y: 13; options: [[true, win.t("follow_tuxstyle")], [false, win.t("own_look")]]; value: skin.follows; onPicked: v => skin.follows = v }
        }
    }
}
