import QtQuick

Image {
    property string name
    property color ink: win.ink
    property int side: 18
    width: side; height: side
    sourceSize: Qt.size(side * 2, side * 2)
    smooth: true; mipmap: true
    property color detail: ink === win.ink ? win.detail : ink
    source: name ? "image://glyph/" + name + "/" + ("" + ink).slice(-6) + "/" + ("" + detail).slice(-6) : ""
}
