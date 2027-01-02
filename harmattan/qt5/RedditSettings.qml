import QtQuick 2.0
import com.nokia.meego 2.0

AbstractPage {
    id: settings
    signal useApi(bool frontPage)
    signal leave()
    property bool collapseReplies: true
    signal toggleReplies()
    signal sourceChosen(string sourceKey)
    property string currentSource
    property var keys: ["API", "Public", "Redlib", "Saved", "Desktop"]
    property var names: ["Reddit API", "Public Reddit", "Redlib", "Saved pages", "Desktop companion"]
    property bool editing: false
    property bool reloadAfterRemoval: false
    onBusyChanged: {
        if (!busy && reloadAfterRemoval) {
            reloadAfterRemoval = false
            if (!reddit.saved) sourceChosen("API")
        }
    }
    property bool choosingApi: false
    property bool api: choosingApi || currentSource === "API"
    property string account: reddit.username ? qsTr("Signed in as u/%1").arg(reddit.username) : qsTr("Signed in")
    function choose(key) {
        top()
        choosingApi = key === "API" && !reddit.clientId
        if (!choosingApi && key !== currentSource) sourceChosen(key)
    }
    SelectionDialog {
        id: sources
        objectName: "sources"
        visible: status !== DialogStatus.Closed
        enabled: status === DialogStatus.Open
        titleText: qsTr("Source")
        model: settings.names
        onAccepted: {
            if (!settings.overview || settings.editing) return
            var key = settings.keys[selectedIndex]
            if (key === "Redlib" && settings.currentSource !== key) confirmRedlib.open()
            else if (key) settings.choose(key)
        }
    }
    QueryDialog {
        id: confirmRedlib
        objectName: "confirmRedlib"
        visible: status !== DialogStatus.Closed
        enabled: status === DialogStatus.Open
        titleText: qsTr("Use Redlib?")
        message: qsTr("redlib.hbubli.cc will see your IP address and the pages you read. No Reddit credentials are sent.")
        acceptButtonText: qsTr("Use Redlib")
        rejectButtonText: qsTr("Cancel")
        onAccepted: settings.choose("Redlib")
    }
    QueryDialog {
        id: removeApi
        objectName: "removeApi"
        visible: status !== DialogStatus.Closed
        enabled: status === DialogStatus.Open
        titleText: qsTr("Remove API settings?")
        message: qsTr("This signs you out, removes your saved sign-in and clears the client ID and redirect URL.")
        acceptButtonText: qsTr("Remove")
        rejectButtonText: qsTr("Cancel")
        onAccepted: reddit.forget()
    }
    property string method: ""
    property bool paste: false
    property bool success: false
    property bool active: !!reddit.loginUrl || reddit.wifiActive
    property bool overview: !active && !reddit.checkingLogin && !success && method !== "wifi"
    property bool manual: !!reddit.loginUrl && !reddit.wifiActive
    title: manual ? (paste ? qsTr("Paste return link") : qsTr("Scan QR code")) :
           reddit.checkingLogin || active || success || method === "wifi" ? qsTr("Reddit sign-in") : editing ? qsTr("API settings") : qsTr("Settings")
    busy: reddit.busy

    function reset() {
        editing = false
        choosingApi = false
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
        if (!reddit.clientId || reddit.busy) return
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
    tools: Item {
        anchors.fill: parent
        ToolIcon {
            objectName: "settingsBack"
            anchors { left: parent.left; verticalCenter: parent.verticalCenter }
            platformIconId: "toolbar-back"
            enabled: !reddit.busy || reddit.wifiActive
            onClicked: {
                if (settings.success) settings.useApi(true)
                else if (settings.manual && settings.paste) {
                    callback.text = ""
                    settings.paste = false
                    settings.top()
                }
                else if (settings.active || settings.method === "wifi") settings.cancel()
                else if (settings.editing) { settings.editing = false; settings.top() }
                else settings.leave()
            }
        }
        ToolButton {
            objectName: "pasteLink"
            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
            visible: settings.manual && !settings.paste
            width: 160
            text: qsTr("Paste link")
            onClicked: { settings.paste = true; settings.top() }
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
            Column {
                width: parent.width
                visible: settings.overview && !settings.editing
                SettingsRow {
                    objectName: "sourceRow"
                    title: qsTr("Source")
                    value: settings.names[Math.max(0, settings.keys.indexOf(settings.api ? "API" : settings.currentSource))]
                    enabled: !reddit.busy
                    onClicked: {
                        sources.selectedIndex = settings.keys.indexOf(settings.api ? "API" : settings.currentSource)
                        sources.open()
                    }
                }
                Item { width: 1; height: settings.api ? 0 : 16 }
                Label {
                    width: parent.width
                    visible: !settings.api
                    text: settings.currentSource === "Public" ? qsTr("Read public Reddit pages without a client ID.") :
                          settings.currentSource === "Redlib" ? qsTr("Pages come from redlib.hbubli.cc.") :
                          settings.currentSource === "Saved" ? qsTr("Read pages saved in MyDocs/Quickddit.") :
                          qsTr("Connect to the desktop companion over SSH.")
                    font.pixelSize: 22
                }
                Column {
                    visible: settings.api
                    width: parent.width
                    Item { width: 1; height: 16 }
                    Label { width: parent.width; font.bold: true; font.pixelSize: 26; text: qsTr("Reddit account") }
                    Label {
                        width: parent.width
                        font.pixelSize: 22
                        textFormat: Text.PlainText
                        color: "#b2b2b4"
                        text: reddit.signedIn ? settings.account :
                              reddit.saved ? qsTr("Signed out") :
                              reddit.clientId ? qsTr("Browsing without an account") : qsTr("Enter a client ID to browse Reddit.")
                    }
                    Label {
                        width: parent.width
                        font.pixelSize: 22
                        textFormat: Text.PlainText
                        wrapMode: Text.WordWrap
                        text: reddit.storageMessage || reddit.message
                        visible: !!text
                    }
                    Item { width: 1; height: 16 }
                    Button {
                        visible: reddit.signedIn
                        width: Math.min(322, parent.width)
                        anchors.horizontalCenter: parent.horizontalCenter
                        enabled: !reddit.busy
                        text: qsTr("Sign out")
                        onClicked: {
                            reddit.signOut()
                            if (reddit.busy) settings.reloadAfterRemoval = true
                            else settings.sourceChosen("API")
                        }
                    }
                    Column {
                        width: parent.width
                        visible: !!reddit.clientId && !reddit.signedIn
                        enabled: !reddit.busy
                        SettingsRow {
                            visible: reddit.saved
                            title: qsTr("Restore saved sign-in")
                            onClicked: { settings.top(); reddit.restoreLogin() }
                        }
                        SettingsRow {
                            objectName: "qrRow"
                            title: qsTr("QR code")
                            detail: qsTr("Sign in with another phone")
                            onClicked: settings.start("qr")
                        }
                        SettingsRow {
                            objectName: "wifiRow"
                            title: qsTr("Wi-Fi sign-in")
                            detail: qsTr("Use a computer on this network")
                            onClicked: settings.start("wifi")
                        }
                        SettingsRow {
                            objectName: "browserRow"
                            title: qsTr("Phone browser")
                            detail: qsTr("Sign in on this phone")
                            onClicked: settings.start("browser")
                        }
                        SettingsRow {
                            visible: reddit.embedded
                            title: qsTr("Experimental login window")
                            onClicked: settings.start("embedded")
                        }
                    }
                    Item { width: 1; height: reddit.signedIn ? 20 : 12 }
                    SettingsRow {
                        title: reddit.clientId ? qsTr("API settings") : qsTr("Set up Reddit API")
                        detail: qsTr("Client ID and redirect URL")
                        enabled: !reddit.busy
                        onClicked: {
                            client.text = reddit.clientId
                            redirect.text = reddit.redirectUrl
                            settings.editing = true
                            settings.top()
                        }
                    }
                    Item {
                        width: parent.width
                        height: Math.max(84, collapseLabel.height + 24)
                        Label {
                            id: collapseLabel
                            anchors { left: parent.left; right: collapseSwitch.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
                            text: qsTr("Collapse replies by default")
                            wrapMode: Text.WordWrap
                            font.pixelSize: 24
                            MouseArea { anchors.fill: parent; onClicked: settings.toggleReplies() }
                        }
                        Switch {
                            id: collapseSwitch
                            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                            Binding { target: collapseSwitch; property: "checked"; value: settings.collapseReplies }
                            onCheckedChanged: if (checked !== settings.collapseReplies) settings.toggleReplies()
                        }
                    }
                }
            }
            Label {
                width: parent.width
                visible: !settings.overview && !settings.manual
                font.bold: true
                font.pixelSize: 26
                textFormat: Text.PlainText
                text: reddit.checkingLogin ? reddit.message :
                      settings.method === "wifi" ? qsTr("Wi-Fi sign-in") : settings.account
            }
            Label {
                width: parent.width
                visible: settings.api && !!text
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                text: reddit.checkingLogin || (settings.overview && !settings.editing) ? "" :
                      (settings.success || settings.editing) && reddit.storageMessage ? reddit.storageMessage : reddit.message
            }
            Column {
                width: parent.width
                visible: settings.success
                spacing: 12
                Button {
                    width: parent.width
                    text: qsTr("View frontpage")
                    enabled: !reddit.busy
                    onClicked: settings.useApi(true)
                }
                Button {
                    width: parent.width
                    text: reddit.saved ? qsTr("Update saved sign-in") : qsTr("Save sign-in on this phone")
                    enabled: !reddit.busy
                    onClicked: reddit.saveLogin()
                }
                Button {
                    width: parent.width
                    text: qsTr("Back to settings")
                    enabled: !reddit.busy
                    onClicked: { settings.reset(); settings.sourceChosen("API") }
                }
            }
            Column {
                visible: settings.editing
                width: parent.width
                spacing: 12
                Label { width: parent.width; text: qsTr("Client ID") }
                TextField {
                    id: client
                    width: parent.width
                    placeholderText: qsTr("ID below the installed app name")
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    maximumLength: 128
                    readOnly: reddit.busy
                }
                Label { width: parent.width; text: qsTr("Redirect URL") }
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
                    text: qsTr("Use the exact URL registered with Reddit, including the port and final slash.")
                }
                Button {
                    width: parent.width
                    enabled: !reddit.busy && !!client.text.trim() && !!redirect.text.trim()
                    text: qsTr("Save")
                    onClicked: {
                        settings.top()
                        if (reddit.configure(client.text, redirect.text)) {
                            settings.reset()
                            settings.sourceChosen("API")
                        }
                    }
                }
                Button {
                    width: parent.width
                    visible: reddit.signedIn
                    enabled: !reddit.busy
                    text: reddit.saved ? qsTr("Update saved sign-in") : qsTr("Save sign-in on this phone")
                    onClicked: { settings.top(); reddit.saveLogin() }
                }
                Button {
                    width: parent.width
                    visible: reddit.saved && !reddit.signedIn
                    enabled: !reddit.busy
                    text: qsTr("Remove saved sign-in")
                    onClicked: reddit.signOut()
                }
                Button {
                    width: parent.width
                    enabled: !reddit.busy
                    text: qsTr("Remove API settings")
                    visible: !!reddit.clientId
                    onClicked: removeApi.open()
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
                    text: qsTr("Scan with your other phone and tap Allow on Reddit.")
                }
                Button {
                    objectName: "copyLink"
                    width: parent.width
                    text: qsTr("Copy link")
                    onClicked: reddit.copyLoginUrl()
                }
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    objectName: "qrImage"
                    cache: false
                    smooth: false
                    source: settings.manual && !settings.paste ? reddit.loginQr() : ""
                    width: Math.min(parent.width, implicitWidth)
                    height: width
                }
            }
            Column {
                width: parent.width
                visible: settings.manual && settings.paste
                spacing: 12
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    text: qsTr("Copy the address after Allow, even if the page won’t load. It starts with %1").arg(reddit.redirectUrl)
                }
                TextField {
                    id: callback
                    objectName: "callback"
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
                    text: callback.issue || qsTr("Link matches. Tap Finish sign-in.")
                }
                Button {
                    id: finishLogin
                    objectName: "finishLogin"
                    width: parent.width
                    text: qsTr("Finish sign-in")
                    enabled: settings.manual && !reddit.busy && !!callback.text.trim() && !callback.issue
                    onClicked: { settings.top(); reddit.complete(callback.text) }
                }
                Button {
                    width: parent.width
                    objectName: "clipboard"
                    text: qsTr("Paste from clipboard")
                    onClicked: { callback.text = ""; callback.paste(); settings.top() }
                }
            }
            Button {
                width: parent.width
                visible: settings.paste || settings.method === "wifi"
                text: qsTr("Cancel sign-in")
                onClicked: settings.cancel()
            }
        }
    }
    ScrollDecorator { flickableItem: scroll }
}
