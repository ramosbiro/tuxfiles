import QtQuick
import QtQuick.Controls

/** A folder of another computer. The password is asked each time: it is not kept. */
Popup {
    id: me
    property string url                  // the known one that is being opened
    property string kind: "smb"
    property string problem
    property string question
    function ask(one) {
        url = one && one.url || ""; kind = one && one.kind || "smb"; problem = question = ""
        host.text = one && one.host || ""; folder.text = one && one.folder || ""; user.text = one && one.user || ""; domain.text = one && one.domain || ""; secret.text = ""
        open(); (url ? secret.edit : host.edit).forceActiveFocus()
    }
    function run() {
        if (servers.busy) return
        problem = ""
        servers.connectTo({kind: kind, host: host.text, folder: folder.text, user: user.text, domain: kind === "smb" ? domain.text : ""}, secret.text)
    }
    Connections {
        target: servers
        function onConnected(path) { secret.text = ""; me.question = ""; me.close(); win.go(path) }
        function onFailed(reason, detail) { me.question = ""; me.problem = win.t("net_" + reason) + (detail ? "\n" + detail : ""); if (reason === "password") { secret.text = ""; secret.edit.forceActiveFocus() } if (!me.opened) win.sorry(win.t("net_title"), me.problem) }
        function onAsked(question) { me.question = question }
    }
    onClosed: { if (servers.busy) servers.stop(); secret.text = "" }
    parent: Overlay.overlay; anchors.centerIn: parent; modal: true; focus: true; padding: 20
    width: Math.min(460, parent ? parent.width - 40 : 460)
    Overlay.modal: Rectangle { color: "#99000000" }
    background: Rectangle { radius: win.r(16); color: win.panel; border.width: win.rim; border.color: win.line }

    component Field: Column {
        id: f
        property alias text: edit.text
        property alias edit: edit
        property string name
        property string hint
        property bool hidden: false
        spacing: 5
        Label { text: f.name; color: win.dim; font.pixelSize: win.px(12) }
        TextField {
            id: edit
            width: f.width; height: 38; leftPadding: 12; color: win.ink; selectionColor: win.accent; placeholderText: f.hint; placeholderTextColor: win.dim; enabled: !servers.busy
            echoMode: f.hidden ? TextInput.Password : TextInput.Normal; inputMethodHints: f.hidden ? Qt.ImhSensitiveData | Qt.ImhNoPredictiveText : Qt.ImhNoAutoUppercase; Accessible.name: f.name
            background: Rectangle { radius: win.r(12); color: win.ground; border.width: 1; border.color: edit.activeFocus ? win.accent : win.line }
            onAccepted: me.run()
        }
    }
    contentItem: Column {
        spacing: 13
        Label { width: parent.width; text: win.t("net_title"); color: win.ink; font.pixelSize: win.px(17); font.weight: Font.DemiBold }
        Row {
            spacing: 8
            Press { main: me.kind === "smb"; text: win.t("net_smb"); onClicked: me.kind = "smb" }
            Press { main: me.kind === "sftp"; text: "SFTP (SSH)"; onClicked: me.kind = "sftp" }
        }
        Field {
            id: host
            width: parent.width; name: win.t("net_host"); hint: me.kind === "smb" ? "\\\\servidor\\pasta" : "servidor"
            edit.onTextEdited: {      // the whole address may be pasted here
                if (!/[\\/]/.test(text.replace(/^[\\/]+/, "")) ) return
                const w = servers.split(text)
                if (!w.host || !w.folder) return
                if (w.kind) me.kind = w.kind
                if (w.user) user.text = w.user
                if (w.domain) domain.text = w.domain
                folder.text = w.folder; text = w.host
            }
        }
        Field { id: folder; width: parent.width; name: win.t("folder"); hint: me.kind === "smb" ? win.t("net_share") : win.t("net_home") }
        Row {
            width: parent.width; spacing: 10
            Field { id: user; width: me.kind === "smb" ? (parent.width - 10) / 2 : parent.width; name: win.t("net_user") }
            Field { id: domain; visible: me.kind === "smb"; width: (parent.width - 10) / 2; name: win.t("net_domain"); hint: win.t("net_optional") }
        }
        Field { id: secret; width: parent.width; name: win.t("net_secret"); hidden: true }
        Label { width: parent.width; wrapMode: Text.Wrap; color: win.dim; font.pixelSize: win.px(12); text: win.t("net_note") }
        Label { width: parent.width; visible: text; wrapMode: Text.Wrap; color: win.red; textFormat: Text.PlainText; text: me.problem; maximumLineCount: 6; elide: Text.ElideRight }
        Column {
            width: parent.width; visible: me.question; spacing: 10
            Label { width: parent.width; wrapMode: Text.Wrap; color: win.ink; font.weight: Font.DemiBold; text: win.t("net_new") }
            Label { width: parent.width; wrapMode: Text.Wrap; color: win.dim; textFormat: Text.PlainText; text: me.question; font.pixelSize: win.px(12) }
        }
        Item {
            width: parent.width; height: 38
            Press { visible: me.url !== "" && !servers.busy; text: win.t("net_forget"); onClicked: { servers.forget(me.url); me.close() } }
            Row {
                anchors.right: parent.right; spacing: 8
                BusyIndicator { visible: servers.busy && !me.question; running: visible; width: 34; height: 34 }
                Press { text: win.t("cancel"); onClicked: me.close() }
                Press { visible: !me.question; main: true; text: win.t("net_join"); enabled: !servers.busy; onClicked: me.run() }
                Press { visible: me.question; main: true; text: win.t("net_trust"); onClicked: { me.question = ""; servers.answer(true) } }
            }
        }
    }
}
