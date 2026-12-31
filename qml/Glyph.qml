import QtQuick

Image {
    property string name
    property color ink: win.sign
    property int side: 18
    width: side * win.look.lines_s / 100; height: width
    sourceSize: Qt.size(side * 2, side * 2)
    smooth: true; mipmap: true
    property color detail: ink === win.sign ? win.detail : ink
    source: name ? "image://glyph/" + name + "/" + ("" + ink).slice(-6) + "/" + ("" + detail).slice(-6) + (win.look.lines_w !== 1.8 ? "/" + (win.look.lines_w - 1.8).toFixed(2) : "") : ""
}
