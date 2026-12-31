import QtQuick
import QtQuick.Controls

/** A colour: first the words (as the system, same as the icons), then the colours, then any other. */
Card {
    id: me
    property string value
    property var words: []
    property bool wide: false
    signal picked(string value)
    readonly property var few: ["#3daee9", "#4c8dff", "#7c5cff", "#c05cff", "#ff5c9a", "#f0525a", "#ff8a3d", "#ffc53d", "#5ccf6b", "#2fe3c2", "#9aa4b2", "#ffffff", "#000000"]
    readonly property var more: ["#0ea5e9", "#1d4ed8", "#4338ca", "#7e22ce", "#a21caf", "#be185d", "#b91c1c", "#c2410c", "#b45309", "#a16207", "#4d7c0f", "#15803d", "#0f766e", "#155e75", "#334155", "#1f2937", "#93c5fd", "#c4b5fd", "#f0abfc", "#fda4af", "#fdba74", "#fde68a", "#bef264", "#86efac", "#99f6e4", "#a5f3fc", "#e2e8f0", "#78716c", "#44403c", "#0b1220", "#12181f"]
    readonly property bool odd: value[0] === "#" && few.indexOf(value) < 0 && (!wide || more.indexOf(value) < 0)
    Words { visible: me.words.length > 0; options: me.words; value: me.value; onPicked: v => me.picked(v) }
    Grid {
        id: grid
        readonly property real cell: (width - 7 * 8) / 8
        width: parent.width; columns: 8; spacing: 8
        component Dot: AbstractButton {
            property color of
            property bool on: false
            width: grid.cell; height: width; hoverEnabled: true
            background: Rectangle { radius: win.r(11); color: parent.of; border.width: 1; border.color: win.mix(parent.of, win.ink, 0.25); Rectangle { visible: parent.parent.on || parent.parent.activeFocus; anchors { fill: parent; margins: -3 } radius: parent.radius + 3; color: "transparent"; border.width: 2; border.color: win.ink } }
        }
        Repeater { model: me.few; Dot { required property string modelData; of: modelData; on: me.value === modelData; Accessible.name: modelData; onClicked: me.picked(modelData) } }
        Dot {
            of: me.odd ? me.value : win.card; on: me.odd; Accessible.name: win.t("other_colour")
            Canvas { visible: !me.odd; anchors { fill: parent; margins: 1 } onPaint: { const x = getContext("2d"), g = x.createConicalGradient(width / 2, height / 2, 0), r = Math.min(win.r(10), width / 2); ["#f00", "#f0f", "#00f", "#0ff", "#0f0", "#ff0", "#f00"].forEach((c, i) => g.addColorStop(i / 6, c)); x.fillStyle = g; x.beginPath(); x.roundedRect(0, 0, width, height, r, r); x.fill() } }
            onClicked: { map.start(me.value[0] === "#" ? me.value : "" + win.main); map.open() }
        }
        Repeater { model: me.wide ? me.more : []; Dot { required property string modelData; of: modelData; on: me.value === modelData; Accessible.name: modelData; onClicked: me.picked(modelData) } }
        Dot { of: win.card; Accessible.name: win.t("all_colours"); Glyph { anchors.centerIn: parent; name: me.wide ? "chevron-up" : "chevron-down" } onClicked: me.wide = !me.wide }
    }

    Popup {
        id: map
        property real h: 0
        property real s: 1
        property real v: 1
        readonly property color now: Qt.hsva(h, s, v, 1)
        function start(c) { const q = Qt.color(c); h = Math.max(0, q.hsvHue); s = q.hsvSaturation; v = q.hsvValue; hex.text = c }
        function tell() { hex.text = ("" + now).slice(-6).padStart(7, "#"); me.picked(hex.text) }
        parent: Overlay.overlay; anchors.centerIn: parent; width: 296; padding: 16; modal: true
        Overlay.modal: Rectangle { color: "transparent" }
        background: Rectangle { radius: win.r(16); color: win.card; border.width: 1; border.color: win.line }
        contentItem: Column {
            spacing: 14
            Rectangle {
                width: 264; height: 160; radius: 10; color: Qt.hsva(map.h, 1, 1, 1)
                Rectangle { anchors.fill: parent; radius: 10; gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: "#ffffff" } GradientStop { position: 1; color: "#00ffffff" } } }
                Rectangle { anchors.fill: parent; radius: 10; gradient: Gradient { GradientStop { position: 0; color: "#00000000" } GradientStop { position: 1; color: "#000000" } } }
                Rectangle { x: map.s * parent.width - 9; y: (1 - map.v) * parent.height - 9; width: 18; height: 18; radius: 9; color: map.now; border.width: 2; border.color: "#ffffff" }
                MouseArea { anchors.fill: parent; preventStealing: true; function at(m) { map.s = Math.max(0, Math.min(1, m.x / width)); map.v = 1 - Math.max(0, Math.min(1, m.y / height)); map.tell() } onPressed: m => at(m); onPositionChanged: m => at(m) }
            }
            Rectangle {
                width: 264; height: 16; radius: 8
                gradient: Gradient { orientation: Gradient.Horizontal; GradientStop { position: 0; color: "#ff0000" } GradientStop { position: 0.167; color: "#ffff00" } GradientStop { position: 0.333; color: "#00ff00" } GradientStop { position: 0.5; color: "#00ffff" } GradientStop { position: 0.667; color: "#0000ff" } GradientStop { position: 0.833; color: "#ff00ff" } GradientStop { position: 1; color: "#ff0000" } }
                Rectangle { x: map.h * parent.width - 10; y: -2; width: 20; height: 20; radius: 10; color: Qt.hsva(map.h, 1, 1, 1); border.width: 2; border.color: "#ffffff" }
                MouseArea { anchors { fill: parent; margins: -8 } preventStealing: true; function at(m) { map.h = Math.max(0, Math.min(0.999, (m.x - 8) / (width - 16))); map.tell() } onPressed: m => at(m); onPositionChanged: m => at(m) }
            }
            Row {
                spacing: 8
                Rectangle { width: 38; height: 38; radius: win.r(12); color: map.now; border.width: 1; border.color: win.line }
                TextField { id: hex; width: 118; height: 38; color: win.ink; leftPadding: 12; maximumLength: 7; selectByMouse: true; selectionColor: win.accent; background: Rectangle { radius: win.r(12); color: win.ground; border.width: 1; border.color: hex.activeFocus ? win.accent : win.line } onTextEdited: if (/^#[0-9a-fA-F]{6}$/.test(text)) { const t = text.toLowerCase(); map.start(t); me.picked(t) } }
                Press { width: 92; text: win.t("done"); main: true; onClicked: map.close() }
            }
        }
    }
}
