import QtQuick
import QtQuick.Controls

Rectangle {
    id: me
    property bool late: false      // what takes less than a moment shows nothing
    Timer { running: work.busy; interval: 500; onTriggered: me.late = true }
    Connections { target: work; function onChanged() { if (!work.busy) me.late = false } }
    visible: work.busy && late
    width: 340; height: col.height + 28; radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line
    Column {
        id: col
        x: 16; y: 14; width: parent.width - 32; spacing: 9
        Item {
            width: parent.width; height: 32
            Label { anchors.verticalCenter: parent.verticalCenter; text: work.paused ? win.t("paused") : win.t("doing_" + work.doing); color: win.ink; font.weight: Font.Medium }
            Row {
                anchors.right: parent.right
                Tool { implicitHeight: 32; glyph: work.paused ? "player-play" : "player-pause"; hint: work.paused ? win.t("resume") : win.t("pause"); onClicked: work.paused = !work.paused }
                Tool { implicitHeight: 32; glyph: "x"; hint: win.t("cancel"); onClicked: work.stop() }
            }
        }
        Rectangle { width: parent.width; height: 6; radius: 3; color: win.soft; Rectangle { width: Math.max(6, parent.width * work.part); height: 6; radius: 3; color: win.accent } }
        Label { width: parent.width; elide: Text.ElideMiddle; text: work.file; color: win.dim; font.pixelSize: win.px(12) }
        Label {
            width: parent.width; elide: Text.ElideRight; color: win.dim; font.pixelSize: win.px(12)
            text: [Math.floor(work.part * 100) + "%", work.speed > 0 && !work.paused ? app.size(work.speed) + "/s" : "", work.left >= 0 && !work.paused ? win.lasts(work.left) : "", work.waiting ? win.t("waiting").arg(work.waiting) : ""].filter(x => x).join("  ·  ")
        }
    }
}
