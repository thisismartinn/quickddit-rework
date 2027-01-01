import QtQuick 2.0
import com.nokia.meego 2.0

AbstractPage {
    id: settings
    signal useApi(bool frontPage)
    signal leave()
    property string method: ""
    property bool paste: false
    property bool success: false
    property bool active: !!reddit.loginUrl || reddit.wifiActive
    property bool overview: !active && !reddit.checkingLogin && !success && method !== "wifi"
    property bool manual: !!reddit.loginUrl && !reddit.wifiActive
    title: reddit.checkingLogin || active || success || method === "wifi" ? qsTr("Reddit sign-in") : qsTr("Reddit API settings")
    busy: reddit.busy

    function reset() {
        method = ""
        success = false
        paste = false
        callback.text = ""
        client.text = reddit.clientId
        redirect.text = reddit.redirectUrl
        scroll.contentY = 0
    }
    function top() {
        Qt.inputMethod.hide()
        scroll.contentY = 0
    }
    function start(kind) {
        top()
        if (!reddit.configure(client.text, redirect.text)) return
        method = kind
        if (kind === "wifi") return
        reddit.begin()
        if (!reddit.loginUrl) return
        if (kind === "browser") {
            paste = true
            if (!Qt.openUrlExternally(reddit.loginUrl)) paste = false
        } else if (kind === "embedded") reddit.openLogin()
    }
    function cancel() {
        reddit.cancelLogin()
        reset()
        top()
    }
    onActiveChanged: if (!active) {
        callback.text = ""
        paste = false
        method = ""
        top()
    }
    Connections {
        target: reddit
        function onAuthorized() {
            settings.success = true
            settings.top()
        }
    }
    tools: ToolBarLayout {
        ToolIcon {
            anchors.left: parent.left
            platformIconId: "toolbar-back"
            enabled: !reddit.busy || reddit.wifiActive
            onClicked: {
                if (settings.success) settings.useApi(true)
                else if (settings.active || settings.method === "wifi") settings.cancel()
                else settings.leave()
            }
        }
    }
    Flickable {
        id: scroll
        anchors.fill: parent
        clip: true
        contentHeight: form.height + 32
        Column {
            id: form
            x: 16
            y: 16
            width: parent.width - 32
            spacing: 14
            Label {
                width: parent.width
                font.bold: true
                font.pixelSize: 28
                color: reddit.signedIn && !settings.active && !reddit.checkingLogin ? "#79d9a1" : constant.colorLight
                text: reddit.checkingLogin ? qsTr("Verifying account…") :
                      settings.manual ? (settings.paste ? qsTr("2 of 2 · Finish sign-in") : qsTr("1 of 2 · Approve on Reddit")) :
                      settings.method === "wifi" ? qsTr("Wi-Fi sign-in") :
                      reddit.signedIn ? qsTr("Signed in to Reddit") :
                      reddit.saved ? qsTr("Saved sign-in available") :
                      reddit.clientId ? qsTr("Public browsing") : qsTr("Set up Reddit API")
            }
            Label {
                width: parent.width
                textFormat: Text.PlainText
                visible: !!text
                text: reddit.checkingLogin ? "" : reddit.message
            }
            Label {
                width: parent.width
                visible: settings.success
                text: qsTr("Your personal feed is ready. Save this sign-in if you want to restore it after closing Quickddit.")
            }
            Button {
                width: parent.width
                visible: reddit.signedIn && (settings.overview || settings.success)
                enabled: !reddit.busy
                text: qsTr("Open my Front Page")
                onClicked: settings.useApi(true)
            }
            Button {
                width: parent.width
                visible: (settings.overview || settings.success) && (reddit.signedIn || reddit.saved)
                enabled: !reddit.busy
                text: !reddit.signedIn ? qsTr("Restore saved sign-in") :
                      reddit.saved ? qsTr("Update saved sign-in") : qsTr("Save sign-in on this phone")
                onClicked: {
                    settings.top()
                    if (reddit.signedIn) reddit.saveLogin()
                    else reddit.restoreLogin()
                }
            }
            Button {
                visible: settings.success
                width: parent.width
                text: qsTr("Back to API settings")
                enabled: !reddit.busy
                onClicked: settings.reset()
            }
            Column {
                visible: settings.overview
                width: parent.width
                spacing: 12
                Label { width: parent.width; text: qsTr("Installed app client ID") }
                TextField {
                    id: client
                    width: parent.width
                    placeholderText: qsTr("Client ID below the app name")
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    maximumLength: 128
                    readOnly: reddit.busy
                }
                Button {
                    width: parent.width
                    enabled: !reddit.busy
                    text: qsTr("Save and use Reddit API")
                    onClicked: {
                        settings.top()
                        if (reddit.configure(client.text, redirect.text)) settings.useApi(false)
                    }
                }
                Label { width: parent.width; font.bold: true; text: qsTr("Account sign-in · optional") }
                Label { width: parent.width; text: qsTr("Registered redirect URL") }
                TextField {
                    id: redirect
                    width: parent.width
                    placeholderText: "http://127.0.0.1:8080/"
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    maximumLength: 256
                    readOnly: reddit.busy
                }
                Label {
                    width: parent.width
                    font.pixelSize: 22
                    text: qsTr("Match Reddit’s app settings exactly, including the host, port, path and final slash.")
                }
                Button { width: parent.width; enabled: !reddit.busy; text: qsTr("Sign in with QR code"); onClicked: settings.start("qr") }
                Button { width: parent.width; enabled: !reddit.busy; text: qsTr("Wi-Fi sign-in"); onClicked: settings.start("wifi") }
                Button { width: parent.width; enabled: !reddit.busy; text: qsTr("Use system browser"); onClicked: settings.start("browser") }
                Button {
                    visible: reddit.embedded
                    width: parent.width
                    enabled: !reddit.busy
                    text: qsTr("Open experimental login window")
                    onClicked: settings.start("embedded")
                }
                Button {
                    width: parent.width
                    enabled: !reddit.busy
                    text: qsTr("Forget client ID and sign out")
                    visible: !!reddit.clientId
                    onClicked: { settings.top(); reddit.forget() }
                }
            }
            Column {
                width: parent.width
                visible: settings.method === "wifi"
                spacing: 12
                Label {
                    width: parent.width
                    visible: !reddit.wifiActive
                    text: qsTr("Run wifi_login.py on a computer on the same Wi-Fi and enter its address.")
                }
                TextField {
                    id: computer
                    width: parent.width
                    visible: !reddit.wifiActive
                    placeholderText: qsTr("Computer IP, e.g. 192.168.1.20")
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    maximumLength: 15
                    onAccepted: if (pair.enabled) pair.clicked()
                }
                Button {
                    id: pair
                    width: parent.width
                    visible: !reddit.wifiActive
                    text: qsTr("Connect to computer")
                    enabled: !reddit.busy && !!computer.text.trim()
                    onClicked: { settings.top(); reddit.beginWifi(computer.text) }
                }
                Label {
                    width: parent.width
                    visible: !!reddit.pairingCode
                    horizontalAlignment: Text.AlignHCenter
                    font.bold: true
                    font.pixelSize: 24
                    text: reddit.pairingCode
                }
                Button {
                    width: parent.width
                    visible: !!reddit.pairingCode
                    text: qsTr("Codes match")
                    onClicked: reddit.confirmWifi()
                }
            }
            Column {
                width: parent.width
                visible: settings.manual && !settings.paste
                spacing: 12
                Label {
                    width: parent.width
                    text: qsTr("Sign in at reddit.com on your other phone. Scan in the same browser and choose Allow.")
                }
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    cache: false
                    smooth: false
                    source: settings.manual && !settings.paste ? reddit.loginQr() : ""
                    width: Math.min(parent.width, implicitWidth)
                    height: width
                }
                Button {
                    width: parent.width
                    text: qsTr("Next · Paste return link")
                    onClicked: { settings.paste = true; settings.top() }
                }
                Button { width: parent.width; text: qsTr("Copy authorization link"); onClicked: reddit.copyLoginUrl() }
            }
            Column {
                width: parent.width
                visible: settings.manual && settings.paste
                spacing: 12
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    text: qsTr("Copy the entire address after approval, even if the page fails to load. It starts with %1").arg(reddit.redirectUrl)
                }
                TextField {
                    id: callback
                    width: parent.width
                    maximumLength: 8192
                    placeholderText: qsTr("Paste the full return link")
                    echoMode: TextInput.Password
                    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    property string issue: settings.manual && text.trim() ? reddit.callbackIssue(text) : ""
                    onAccepted: if (finishLogin.enabled) finishLogin.clicked()
                }
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    color: callback.issue ? "#ffae80" : "#79d9a1"
                    visible: !!callback.text.trim()
                    text: callback.issue || qsTr("Link matches this sign-in. Tap Finish sign-in to verify it with Reddit.")
                }
                Button {
                    id: finishLogin
                    width: parent.width
                    text: qsTr("Finish sign-in")
                    enabled: settings.manual && !reddit.busy && !!callback.text.trim() && !callback.issue
                    onClicked: { settings.top(); reddit.complete(callback.text) }
                }
                Button {
                    width: parent.width
                    text: qsTr("Show QR code again")
                    onClicked: { settings.paste = false; settings.top() }
                }
            }
            Button {
                width: parent.width
                visible: settings.active || settings.method === "wifi"
                text: qsTr("Cancel sign-in")
                onClicked: settings.cancel()
            }
        }
    }
    ScrollDecorator { flickableItem: scroll }
}
