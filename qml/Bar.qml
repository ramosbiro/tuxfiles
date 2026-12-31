import QtQuick
import QtQuick.Controls

/** A bar that works at once. The word on its side gives it back to how it came. */
Card {
    id: me
    property alias from: s.from
    property alias to: s.to
    property alias step: s.stepSize
    property real value
    property real plain
    property string unit
    property string plainWord
    signal moved(real value)
    readonly property bool touched: Math.abs(value - plain) > 0.001
    now: touched || !plainWord ? (step < 1 ? +value.toFixed(2) : Math.round(value)) + unit : plainWord
    back: touched ? win.t("standard") : ""
    onUndone: me.moved(plain)
    Slider {
        id: s
        width: parent.width; height: 26; value: me.value; onMoved: me.moved(value); Accessible.name: me.title
        background: Rectangle { x: 9; y: 11; width: s.width - 18; height: 4; radius: 2; color: win.mix(win.card, win.ink, 0.16); Rectangle { width: parent.width * s.visualPosition; height: 4; radius: 2; color: me.touched ? win.accent : win.dim } }
        handle: Rectangle { x: s.visualPosition * (s.width - 18); y: 4; width: 18; height: 18; radius: 9; color: me.touched ? win.accent : win.dim; border.width: s.activeFocus ? 2 : 0; border.color: win.ink }
    }
}
