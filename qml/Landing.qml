import QtQuick

/** Where files may be let go. `to` is the folder they go to. */
DropArea {
    property string to
    keys: ["text/uri-list"]
    onDropped: drop => {
        if (!to) return
        drop.accept(Qt.CopyAction)     // whoever let them go deletes nothing: moving is done here
        const urls = [...drop.urls], place = to
        Qt.callLater(() => win.dropped(urls, place))
    }
}
