import QtQuick
import QtQuick.Controls

Flickable {
    id: me
    contentHeight: all.height + 60; clip: true; focus: true
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
    readonly property var look: skin.follows ? skin.look : skin.own
    readonly property bool mine: !skin.follows
    property string part: app.setting("settingsPart", "look")
    onPartChanged: { app.keep("settingsPart", part); contentY = 0 }
    function set(key, value) { const w = {}; w[key] = value; skin.change(w) }

    component Card: Rectangle {
        id: card
        property string title
        property string note
        default property alias inside: body.data
        width: all.width; height: col.height + 40; radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line
        Column {
            id: col
            x: 20; y: 20; width: parent.width - 40; spacing: 6
            Label { visible: card.title; text: card.title; color: win.ink; font.pixelSize: 16; font.weight: Font.DemiBold }
            Label { visible: card.note; width: parent.width; text: card.note; color: win.dim; wrapMode: Text.Wrap; bottomPadding: 6 }
            Column { id: body; width: parent.width; spacing: 4 }
        }
    }
    /** The name on the left and what changes it on the right, or below it where there is no room. */
    component Line: Item {
        id: l
        property string text
        property string note
        default property alias inside: spot.data
        readonly property Item it: spot.children.length ? spot.children[0] : null
        readonly property bool below: width < 620 || (it && it.implicitWidth > width * 0.62)
        width: parent ? parent.width : 0; height: below ? names.height + spot.height + 26 : Math.max(names.height, spot.height) + 18
        Rectangle { width: parent.width; height: 1; color: win.line; opacity: 0.6 }
        Column {
            id: names
            y: l.below ? 10 : (l.height - height) / 2; width: l.below ? l.width : l.width * 0.36; spacing: 2
            Label { width: parent.width; text: l.text; color: win.ink; wrapMode: Text.Wrap }
            Label { width: parent.width; visible: l.note; text: l.note; color: win.dim; font.pixelSize: 12; wrapMode: Text.Wrap }
        }
        Item { id: spot; width: l.below ? l.width : l.width * 0.62; height: childrenRect.height; x: l.below ? 0 : l.width - width; y: l.below ? names.height + 18 : (l.height - height) / 2 }
    }

    Column {
        id: all
        x: Math.max(20, (me.width - width) / 2); y: 20; width: Math.min(860, me.width - 40); spacing: 16

        Label { text: win.t("settings"); color: win.ink; font.pixelSize: 24; font.weight: Font.DemiBold }
        Pills { width: parent.width; options: [["look", win.t("s_look")], ["layout", win.t("s_layout")], ["files", win.t("s_files")], ["keys", win.t("s_keys")], ["about", win.t("s_about")]]; value: me.part; onPicked: v => me.part = v }

        // how it looks
        Card {
            visible: me.part === "look"
            title: win.t("whose_look"); note: skin.follows ? win.t("follows_note").arg(skin.mode || "TuxStyle") : skin.worn ? win.t("own_note") : skin.installed ? win.t("not_worn_note") : win.t("alone_note")
            Flow {
                width: parent.width; spacing: 8
                Pills { visible: skin.worn; options: [[true, win.t("follow_tuxstyle")], [false, win.t("own_look")]]; value: skin.follows; onPicked: v => skin.follows = v }
                Press { visible: skin.installed; glyph: "external-link"; text: win.t("open_tuxstyle"); implicitHeight: 34; onClicked: skin.open() }
                Press { visible: !skin.installed && !skin.installing; main: true; glyph: "download"; text: win.t("get"); onClicked: win.getTuxStyle() }
                Press { visible: !skin.installed && !skin.installing; glyph: "world"; text: win.t("know_tuxstyle"); onClicked: app.web("https://ramosbiro.github.io/tuxstyle/") }
            }
            Column {
                visible: skin.installing !== ""; width: parent.width; spacing: 8; topPadding: 8
                Label { text: win.t("getting_" + (skin.installing || "look")); color: win.ink }
                Rectangle { width: parent.width; height: 6; radius: 3; color: win.soft; Rectangle { width: Math.max(6, parent.width * (skin.installing === "install" ? 1 : skin.part)); height: 6; radius: 3; color: win.accent } }
            }
        }
        Card {
            visible: me.part === "look"; enabled: me.mine; title: win.t("colours")
            Line { text: win.t("scheme"); Pills { width: parent.width; options: [["", win.t("as_system")], ["dark", win.t("dark")], ["light", win.t("light")]]; value: me.look.scheme; onPicked: v => skin.change({scheme: v, base: v === "light" ? "light" : me.look.base === "light" ? "dark" : me.look.base}) } }
            Line { text: win.t("ground"); Colour { width: parent.width; value: me.look.paper; words: [["", win.t("plain")], ["auto", win.t("as_icons")]]; onPicked: v => me.set("paper", v) } }
            Line { text: win.t("accent"); note: win.t("accent_note"); Colour { width: parent.width; value: me.look.accent; words: [["", win.t("as_system")], ["auto", win.t("as_icons")]]; onPicked: v => me.set("accent", v) } }
            Line { text: win.t("ink"); Colour { width: parent.width; value: me.look.ink; words: [["", win.t("plain")], ["auto", win.t("as_icons")]]; onPicked: v => me.set("ink", v) } }
        }
        Card {
            visible: me.part === "look"; enabled: me.mine; title: win.t("folders_icons")
            Row {
                spacing: 18; bottomPadding: 12
                Repeater { model: ["folder", "folder-download", "folder-pictures", "text-plain", "application-pdf", "application-zip", "audio-mpeg"]; Image { required property string modelData; width: 52; height: 52; sourceSize: Qt.size(104, 104); source: "image://icon/" + skin.turn + "/" + modelData } }
            }
            Line { text: win.t("drawings"); Pills { width: parent.width; options: [["ours", win.t("ours")], ["system", win.t("from_system")]]; value: me.look.icons; onPicked: v => me.set("icons", v) } }
            Line { enabled: me.look.icons === "ours"; text: win.t("filling"); Pills { width: parent.width; options: [["dark", win.t("dark")], ["light", win.t("light")], ["colorful", win.t("colourful")]]; value: me.look.base; onPicked: v => skin.change({base: v, border: v === "colorful" ? "" : me.look.border || "auto"}) } }
            Line { enabled: me.look.icons === "ours"; text: win.t("folder_colour"); Colour { width: parent.width; value: me.look.folder; onPicked: v => me.set("folder", v) } }
            Line { enabled: me.look.icons === "ours"; text: win.t("icon_edge"); Colour { width: parent.width; value: me.look.border; words: [["", win.t("none")], ["auto", win.t("each_own")]]; onPicked: v => me.set("border", v) } }
            Line { enabled: me.look.icons === "ours" && me.look.border !== ""; text: win.t("icon_edge_w"); Range { from: 0.6; to: 3; stepSize: 0.1; value: me.look.width; onMoved: v => me.set("width", v) } }
            Line { enabled: me.look.icons === "ours"; text: win.t("icon_curve"); Range { from: 0; to: 200; stepSize: 5; unit: "%"; value: me.look.icons_r; onMoved: v => me.set("icons_r", v) } }
            Line { text: win.t("glyph_colour"); note: win.t("glyph_note"); Colour { width: parent.width; value: me.look.glyph; words: [["", win.t("as_text")], ["auto", win.t("as_icons")]]; onPicked: v => me.set("glyph", v) } }
        }
        Card {
            visible: me.part === "look"; enabled: me.mine; title: win.t("edges")
            Line { text: win.t("curve"); Range { from: 0; to: 28; stepSize: 1; unit: " px"; value: me.look.curve; onMoved: v => me.set("curve", v) } }
            Line { text: win.t("edge_w"); Range { from: 0; to: 4; stepSize: 0.5; unit: " px"; value: me.look.rim; onMoved: v => me.set("rim", v) } }
            Line { text: win.t("edge_colour"); Colour { width: parent.width; value: me.look.line; words: [["", win.t("plain")], ["auto", win.t("as_icons")]]; onPicked: v => me.set("line", v) } }
            Line { text: win.t("air"); note: win.t("air_note"); Range { from: 30; to: 100; stepSize: 1; unit: "%"; value: me.look.air; onMoved: v => me.set("air", v) } }
        }

        // where things are
        Card {
            visible: me.part === "layout"; title: win.t("s_layout")
            Line { text: win.t("show_as"); Pills { width: parent.width; options: [[false, win.t("icons")], [true, win.t("lines")]]; value: win.lines; onPicked: v => win.lines = v } }
            Line { text: win.t("icon_size"); Range { from: 40; to: 176; stepSize: 8; unit: " px"; value: win.zoom; onMoved: v => win.zoom = v } }
            Line { text: win.t("side_column"); Toggle { checked: win.showSide; onToggled: win.showSide = checked } }
            Line { text: win.t("details_panel"); Toggle { checked: win.showDetails; onToggled: win.showDetails = checked } }
            Line { text: win.t("status_bar"); Toggle { checked: win.showStatus; onToggled: win.showStatus = checked } }
        }
        Card {
            visible: me.part === "layout"; title: win.t("buttons"); note: win.t("buttons_note")
            Flow {
                width: parent.width; spacing: 6; bottomPadding: 12
                Repeater {
                    model: [["cut", "cut", "cut"], ["copy", "copy", "copy"], ["paste", "clipboard", "paste"], ["rename", "edit", "rename"], ["trash", "trash", "trash"], ["undo", "arrow-back-up", "undo"], ["sort", "arrows-sort", "sort"], ["view", "layout-grid", "show_as"], ["details", "info-circle", "details"]]
                    AbstractButton {
                        id: b
                        required property var modelData
                        readonly property bool on: win.has(modelData[0])
                        implicitHeight: 38; implicitWidth: br.implicitWidth + 28; hoverEnabled: true
                        background: Rectangle { radius: win.r(12); color: b.on ? win.chosen : b.hovered ? win.over : "transparent"; border.width: 1; border.color: b.on ? win.accent : win.line }
                        contentItem: Item { opacity: b.on ? 1 : 0.55; Row { id: br; anchors.centerIn: parent; spacing: 8; Glyph { name: b.modelData[1]; anchors.verticalCenter: parent.verticalCenter } Label { text: win.t(b.modelData[2]); color: win.ink; anchors.verticalCenter: parent.verticalCenter } } }
                        onClicked: win.setTool(modelData[0], !on)
                    }
                }
            }
            Line { text: win.t("button_words"); Toggle { checked: win.named; onToggled: win.named = checked } }
        }

        // how it behaves
        Card {
            visible: me.part === "files"; title: win.t("s_files")
            Line { text: win.t("opens_in"); Pills { width: parent.width; options: [["computer", win.t("computer")], ["home", win.t("home")], ["last", win.t("last_place")]]; value: win.first; onPicked: v => win.first = v } }
            Line { text: win.t("click_opens"); Pills { width: parent.width; options: [[false, win.t("two_clicks")], [true, win.t("one_click")]]; value: win.oneClick; onPicked: v => win.oneClick = v } }
            Line { text: win.t("thumbs"); Toggle { checked: win.thumbs; onToggled: win.thumbs = checked } }
            Line { text: win.t("show_hidden"); Toggle { checked: win.showHidden; onToggled: win.showHidden = checked } }
            Line { text: win.t("ask_trash"); Toggle { checked: win.askTrash; onToggled: win.askTrash = checked } }
        }
        Card {
            visible: me.part === "files"; title: win.t("language")
            Pills { width: parent.width; options: [["", win.t("as_system")]].concat(Object.keys(app.languages).map(k => [k, app.languages[k]])); value: me.tongue; onPicked: v => { me.tongue = v; app.speak(v) } }
        }

        Card {
            visible: me.part === "keys"; title: win.t("s_keys")
            Repeater {
                model: [["Ctrl+C  ·  Ctrl+X  ·  Ctrl+V", win.t("copy") + ", " + win.t("cut") + ", " + win.t("paste")], ["Ctrl+Z", win.t("undo")], ["Del", win.t("to_trash")], ["Shift+Del", win.t("erase_forever")], ["F2", win.t("rename")], ["Ctrl+Shift+N", win.t("new_folder")], ["Ctrl+T  ·  Ctrl+W", win.t("new_tab") + ", " + win.t("close_tab")], ["Ctrl+Tab", win.t("next_tab")], ["Alt+←  ·  Alt+→  ·  Alt+↑", win.t("back") + ", " + win.t("forward") + ", " + win.t("up")], ["Alt+Home", win.t("home")], ["Ctrl+L", win.t("write_path")], ["Ctrl+F", win.t("filter")], ["Ctrl+A", win.t("choose_all")], ["Ctrl+H", win.t("show_hidden")], ["Ctrl+1  ·  Ctrl+2", win.t("icons") + ", " + win.t("lines")], ["Ctrl++  ·  Ctrl+-", win.t("icon_size")], ["Alt+Enter", win.t("details")], ["F4", win.t("terminal")], ["F5", win.t("refresh")], ["Ctrl+,", win.t("settings")]]
                Line { required property var modelData; text: modelData[1]; Label { text: modelData[0]; color: win.dim; width: parent.width; horizontalAlignment: me.width < 700 ? Text.AlignLeft : Text.AlignRight } }
            }
        }

        // about it
        Card {
            visible: me.part === "about"
            Row {
                spacing: 20; bottomPadding: 8
                Image { width: 84; height: 84; sourceSize: Qt.size(168, 168); source: "image://icon/" + skin.turn + "/folder" }
                Column { spacing: 4; anchors.verticalCenter: parent.verticalCenter; Label { text: "TuxFiles"; color: win.ink; font.pixelSize: 24; font.weight: Font.DemiBold } Label { text: win.t("version").arg(app.version); color: win.dim } }
            }
            Label { width: parent.width; text: win.t("about_note"); color: win.ink; wrapMode: Text.Wrap; bottomPadding: 12; lineHeight: 1.25 }
            Flow {
                width: parent.width; spacing: 8; bottomPadding: 12
                Press { main: true; glyph: "refresh"; text: me.looking ? win.t("looking") : win.t("look_update"); enabled: !me.looking; onClicked: { me.looking = true; me.found = ""; app.look() } }
                Press { glyph: "world"; text: win.t("code"); onClicked: app.web("https://github.com/ramosbiro/tuxfiles") }
                Press { glyph: "info-circle"; text: win.t("report"); onClicked: app.web("https://github.com/ramosbiro/tuxfiles/issues/new") }
            }
            Label { width: parent.width; visible: text; text: me.found; color: win.dim; wrapMode: Text.Wrap; bottomPadding: 12 }
            Line { text: win.t("made_by"); Label { text: "Leandro Ramos"; color: win.dim } }
            Line { text: win.t("licence"); Label { text: "GPL-3.0-or-later"; color: win.dim } }
            Line { text: win.t("drawn_by"); Label { width: parent.width; text: win.t("drawn_note"); color: win.dim; wrapMode: Text.Wrap } }
            Line { text: win.t("built_with"); Label { text: "Qt " + app.qt; color: win.dim } }
        }
        Card {
            visible: me.part === "about"; title: win.t("family"); note: win.t("family_note")
            Flow { width: parent.width; spacing: 8; Repeater { model: [["TuxStyle", "tuxstyle"], ["TuxTiles", "tuxtiles"], ["TuxKeys", "tuxkeys"], ["TuxVolt", "tuxvolt"], ["TuxGrip", "tuxgrip"]]; Press { required property var modelData; text: modelData[0]; onClicked: app.web("https://ramosbiro.github.io/" + modelData[1] + "/") } } }
        }
        Card {
            visible: me.part === "about"; title: win.t("restore_all"); note: win.t("restore_all_note")
            Press { glyph: "history"; text: win.t("restore_all"); onClicked: win.ask({title: win.t("restore_all") + "?", body: win.t("restore_all_note"), answers: [{text: win.t("restore_all"), main: true, act: () => { win.restoreAll(); me.tongue = "" }}, {text: win.t("cancel")}]}) }
        }
    }
    property string tongue: app.setting("language", "")
    property bool looking: false
    property string found
    Connections { target: app; function onLooked(version, problem) { me.looking = false; me.found = problem ? win.t("look_failed") : version ? win.t("newer").arg(version) : win.t("latest") } }
}
