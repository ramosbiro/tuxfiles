import QtQuick
import QtQuick.Controls
import QtMultimedia

Item {
    id: me
    readonly property string from: parent ? parent.media : ""
    MediaPlayer { id: play; source: me.from ? app.url(me.from) : ""; videoOutput: screen; audioOutput: AudioOutput {} onSourceChanged: if (me.from) play.play() }
    VideoOutput { id: screen; anchors { fill: parent; bottomMargin: 50 } visible: play.hasVideo }
    Row {
        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter } spacing: 12
        Tool { glyph: play.playbackState === MediaPlayer.PlayingState ? "player-pause" : "player-play"; hint: win.t("play"); onClicked: play.playbackState === MediaPlayer.PlayingState ? play.pause() : play.play() }
        Slider {
            id: s
            width: Math.max(160, me.width - 220); height: 36; from: 0; to: Math.max(1, play.duration); value: play.position; focusPolicy: Qt.NoFocus; onMoved: play.position = value
            background: Rectangle { x: 9; y: 16; width: s.width - 18; height: 4; radius: 2; color: win.soft; Rectangle { width: parent.width * s.visualPosition; height: 4; radius: 2; color: win.accent } }
            handle: Rectangle { x: s.visualPosition * (s.width - 18); y: 9; width: 18; height: 18; radius: 9; color: win.accent }
        }
        Label { anchors.verticalCenter: parent.verticalCenter; color: win.dim; text: { const c = ms => Math.floor(ms / 60000) + ":" + String(Math.floor(ms / 1000) % 60).padStart(2, "0"); return c(play.position) + " / " + c(play.duration) } }
    }
}
