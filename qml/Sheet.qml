import QtQuick
import QtQuick.Controls

/** A question over the window. Whoever opens it says what each answer does. */
Popup {
    id: me
    property string title
    property string body
    property string tick                 // a box to mark, when there is one
    property string picture              // a drawing above the title
    property var answers: []             // [{text, main, danger, first, act}]; first: the one the keyboard starts on, when it is not the main one
    property var closing: null           // when it is closed without an answer
    function show(what) {
        title = what.title; body = what.body || ""; tick = what.tick || ""; picture = what.picture || ""; answers = what.answers; closing = what.closing || null
        box.checked = false; open()
    }
    parent: Overlay.overlay; anchors.centerIn: parent
    modal: true; focus: true; padding: 22
    width: Math.min(480, parent ? parent.width - 40 : 480)
    Overlay.modal: Rectangle { color: "#99000000" }
    background: Rectangle { radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line }
    onClosed: { const c = closing; closing = null; if (c) c() }
    contentItem: Column {
        spacing: 14
        Image { visible: me.picture; width: 40; height: 40; sourceSize: Qt.size(80, 80); source: me.picture }
        Label { width: parent.width; text: me.title; color: win.ink; font.pixelSize: win.px(17); font.weight: Font.DemiBold; wrapMode: Text.Wrap }
        Label { width: parent.width; text: me.body; visible: text; color: win.dim; wrapMode: Text.Wrap; lineHeight: 1.25; textFormat: Text.PlainText; maximumLineCount: 14; elide: Text.ElideRight }
        CheckBox {
            id: box
            visible: me.tick; text: me.tick
            indicator: Rectangle { width: 20; height: 20; radius: 6; y: (box.height - 20) / 2; color: box.checked ? win.accent : "transparent"; border.color: box.checked ? win.accent : win.dim; Glyph { anchors.centerIn: parent; side: 14; name: "check"; ink: win.overAccent; visible: box.checked } }
            contentItem: Label { leftPadding: 28; text: box.text; color: win.ink; verticalAlignment: Text.AlignVCenter }
        }
        Flow {
            width: parent.width; spacing: 8; layoutDirection: Qt.RightToLeft
            Repeater {
                model: me.answers
                AbstractButton {
                    id: one
                    required property var modelData
                    text: modelData.text; hoverEnabled: true; focus: me.answers.some(a => a.first) ? !!modelData.first : !!modelData.main
                    implicitWidth: words.implicitWidth + 32; implicitHeight: 38
                    background: Rectangle { radius: win.r(12); color: one.modelData.main ? (one.modelData.danger ? win.red : win.accent) : one.hovered ? win.over : "transparent"; border.color: one.activeFocus ? win.ink : win.line; border.width: one.modelData.main && !one.activeFocus ? 0 : 1; opacity: one.hovered && one.modelData.main ? 0.88 : 1 }
                    contentItem: Label { id: words; text: one.text; color: one.modelData.main ? (one.modelData.danger ? "#ffffff" : win.overAccent) : win.ink; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: { const act = modelData.act, all = box.checked; me.closing = null; me.close(); if (act) act(all) }
                    Keys.onReturnPressed: clicked()
                    Keys.onEnterPressed: clicked()
                }
            }
        }
    }
}
