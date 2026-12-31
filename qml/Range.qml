import QtQuick
import QtQuick.Controls

Row {
    id: me
    property alias from: s.from
    property alias to: s.to
    property alias stepSize: s.stepSize
    property real value
    property string unit
    signal moved(real value)
    spacing: 12; opacity: enabled ? 1 : 0.4
    Slider {
        id: s
        width: 180; height: 28; value: me.value; onMoved: me.moved(value)
        background: Rectangle { x: 9; y: 12; width: s.width - 18; height: 4; radius: 2; color: win.soft; Rectangle { width: parent.width * s.position; height: 4; radius: 2; color: win.accent } }
        handle: Rectangle { x: s.position * (s.width - 18); y: 5; width: 18; height: 18; radius: 9; color: win.ink; border.width: s.activeFocus ? 3 : 0; border.color: win.accent }
    }
    Label { width: 48; anchors.verticalCenter: parent.verticalCenter; horizontalAlignment: Text.AlignRight; color: win.dim; text: (s.stepSize < 1 ? s.value.toFixed(1) : Math.round(s.value)) + me.unit }
}
