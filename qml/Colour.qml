import QtQuick
import QtQuick.Controls

/** A colour: the ready ones, any other, and words such as "as the system" where they make sense: [["", "System"], ["auto", "Same as the icons"]]. */
Flow {
    id: me
    property string value
    property var words: []
    signal picked(string value)
    readonly property var ready: ["#3daee9", "#4c8dff", "#7c5cff", "#c05cff", "#ff5c9a", "#f0525a", "#ff8a3d", "#ffc53d", "#5ccf6b", "#2fe3c2", "#9aa4b2"]
    readonly property bool odd: value !== "" && value !== "auto" && ready.indexOf(value) < 0
    spacing: 8; opacity: enabled ? 1 : 0.4
    Pills { visible: me.words.length > 0; options: me.words; value: me.value; onPicked: v => me.picked(v) }
    Repeater {
        model: me.ready
        AbstractButton {
            id: dot
            required property string modelData
            width: 34; height: 34; Accessible.name: modelData
            background: Rectangle { radius: 17; color: "transparent"; border.width: me.value === dot.modelData || dot.activeFocus ? 2 : 0; border.color: win.ink; Rectangle { anchors { fill: parent; margins: 5 } radius: 12; color: dot.modelData } }
            onClicked: me.picked(modelData)
        }
    }
    Tool { glyph: me.odd ? "" : "plus"; hint: win.t("other_colour"); width: 34; implicitHeight: 34; lit: true; onClicked: { map.start(me.value[0] === "#" ? me.value : "" + win.accent); map.open() } Rectangle { visible: me.odd; anchors.centerIn: parent; width: 22; height: 22; radius: 11; color: me.odd ? me.value : "transparent" } }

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
        background: Rectangle { radius: win.r(16); color: win.panel; border.width: 1; border.color: win.line }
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
