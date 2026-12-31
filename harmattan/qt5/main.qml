import QtQuick 2.0
import com.nokia.meego 2.0

PageStackWindow {
    id: app
    initialPage: home
    Constant { id: constant }
    Binding { target: theme; property: "inverted"; value: true }
    property string sourceName: ""
    property bool apiMode: sourceName === "API"
    property string community: feed.lastCommunity()
    property string sortPath: ""
    property string listing: (community ? "/r/" + community + "/" : "/") + sortPath
    property string threadPath: ""
    property string section: sortPath === "new/" ? "New" : sortPath === "top/" ? "Top" : "Hot"

    function refresh(sort) {
        sortPath = sort
        feed.load(listing)
        posts.positionViewAtBeginning()
    }
    function mode(name) {
        feed.clear()
        discussion.clear()
        threadPath = ""
        community = feed.lastCommunity()
        sourceName = name
        feed.api = discussion.api = apiMode
        feed.redlib = discussion.redlib = name === "Redlib"
        feed.desktop = discussion.desktop = name === "Desktop"
        feed.offline = discussion.offline = name === "Saved"
        if (name === "Public" || name === "Redlib" || apiMode)
            feed.rememberRedlib(name === "Redlib")
        refresh("")
    }
    function setup() {
        client.text = reddit.clientId
        app.pageStack.push(settings)
    }
    Component.onCompleted: mode(reddit.clientId ? "API" : feed.useRedlibOnStart() ? "Redlib" : "Public")

    Connections {
        target: reddit
        function onAuthorized() {
            callback.text = ""
            if (app.pageStack.currentPage === settings) app.pageStack.pop()
            app.mode("API")
        }
    }

    AbstractPage {
        id: home
        title: (app.community ? "r/" + app.community : qsTr("Front Page")) + " · " + app.section + " · " + app.sourceName
        busy: feed.busy
        onHeaderClicked: posts.positionViewAtBeginning()
        tools: ToolBarLayout {
            ToolIcon { platformIconId: "toolbar-back-dimmed"; enabled: false }
            ToolIcon {
                platformIconId: "toolbar-list"
                enabled: !feed.offline
                onClicked: sorts.open()
            }
            ToolIcon {
                platformIconId: "toolbar-refresh"
                enabled: !feed.busy
                onClicked: app.refresh(app.sortPath)
            }
            ToolIcon {
                iconSource: "image://theme/icon-l-user-guide-main-view"
                onClicked: app.setup()
            }
            ToolIcon { platformIconId: "toolbar-view-menu"; onClicked: actions.open() }
        }
        Entries {
            id: posts
            anchors.fill: parent
            reader: feed
            stock: app.apiMode
            route: app.listing
            offerRedlib: app.sourceName === "Public"
            onRequestRedlib: confirmRedlib.open()
            onSelected: {
                app.threadPath = path
                discussion.load(path)
                comments.positionViewAtBeginning()
                app.pageStack.push(detail)
            }
        }
        Menu {
            id: sorts
            MenuLayout {
                MenuItem { text: qsTr("Hot"); onClicked: app.refresh("") }
                MenuItem { text: qsTr("New"); onClicked: app.refresh("new/") }
                MenuItem { text: qsTr("Top"); onClicked: app.refresh("top/") }
            }
        }
        Menu {
            id: actions
            MenuLayout {
                MenuItem {
                    text: qsTr("Subreddits")
                    onClicked: {
                        field.text = app.community
                        app.pageStack.push(subreddits)
                    }
                }
                MenuItem {
                    text: qsTr("Front Page")
                    visible: app.apiMode
                    onClicked: { app.community = ""; app.refresh("") }
                }
                MenuItem { text: qsTr("Reddit API settings"); onClicked: app.setup() }
                MenuItem { text: qsTr("Reading source"); onClicked: sources.open() }
            }
        }
        Menu {
            id: sources
            MenuLayout {
                MenuItem { text: qsTr("Reddit API"); onClicked: app.setup() }
                MenuItem { text: qsTr("Use public pages"); onClicked: app.mode("Public") }
                MenuItem { text: qsTr("Use Redlib"); onClicked: confirmRedlib.open() }
                MenuItem { text: qsTr("Read saved pages"); onClicked: app.mode("Saved") }
                MenuItem { text: qsTr("Desktop login"); onClicked: app.mode("Desktop") }
            }
        }
        QueryDialog {
            id: confirmRedlib
            titleText: qsTr("Use Redlib?")
            message: qsTr("redlib.hbubli.cc will see your IP address and the pages you read. No Reddit credentials are sent.")
            acceptButtonText: qsTr("Use Redlib")
            rejectButtonText: qsTr("Cancel")
            onAccepted: app.mode("Redlib")
        }
    }

    AbstractPage {
        id: subreddits
        title: qsTr("Subreddits")
        tools: ToolBarLayout {
            ToolIcon { anchors.left: parent.left; platformIconId: "toolbar-back"; onClicked: app.pageStack.pop() }
        }
        Column {
            x: 16
            y: 16
            width: parent.width - 32
            spacing: 16
            TextField {
                id: field
                width: parent.width
                placeholderText: qsTr("Subreddit name")
                maximumLength: 35
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                onAccepted: if (go.enabled) go.openFeed()
            }
            Button {
                id: go
                text: qsTr("Open")
                enabled: /^(\/?r\/)?[a-zA-Z0-9_]{1,32}$/.test(field.text.trim())
                function openFeed() {
                    app.community = field.text.trim().replace(/^\/?r\//, "")
                    Qt.inputMethod.hide()
                    app.pageStack.pop()
                    app.refresh(app.sortPath)
                }
                onClicked: openFeed()
            }
        }
    }

    AbstractPage {
        id: settings
        title: qsTr("Reddit API settings")
        busy: reddit.busy
        tools: ToolBarLayout {
            ToolIcon {
                anchors.left: parent.left
                platformIconId: "toolbar-back"
                onClicked: {
                    reddit.cancelLogin()
                    callback.text = ""
                    app.pageStack.pop()
                }
            }
        }
        Flickable {
            anchors.fill: parent
            contentHeight: form.height + 32
            clip: true
            Column {
                id: form
                x: 16
                y: 16
                width: parent.width - 32
                spacing: 14
                Label {
                    width: parent.width
                    text: qsTr("Enter the client ID shown below your installed app name on Reddit. No secret or password is needed.")
                }
                TextField {
                    id: client
                    width: parent.width
                    placeholderText: qsTr("Installed app client ID")
                    inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    maximumLength: 128
                    readOnly: reddit.busy || !!reddit.loginUrl
                }
                Button {
                    text: qsTr("Use Reddit API")
                    width: parent.width
                    enabled: !reddit.busy && !reddit.loginUrl
                    onClicked: {
                        if (!reddit.configure(client.text)) return
                        Qt.inputMethod.hide()
                        app.pageStack.pop()
                        app.mode("API")
                    }
                }
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    visible: text.length > 0
                    text: reddit.message || (reddit.signedIn ? qsTr("Signed in until Quickddit closes.") : "")
                }
                Label {
                    width: parent.width
                    text: qsTr("Optional personal feed: set your app redirect URI to http://127.0.0.1:8765/ and approve read access in your browser.")
                    textFormat: Text.PlainText
                }
                Button {
                    text: reddit.loginUrl ? qsTr("Open browser again") : qsTr("Sign in to Reddit")
                    width: parent.width
                    enabled: !reddit.busy
                    onClicked: {
                        if (!reddit.loginUrl && reddit.configure(client.text)) reddit.begin()
                        if (reddit.loginUrl) Qt.openUrlExternally(reddit.loginUrl)
                    }
                }
                TextField {
                    id: callback
                    width: parent.width
                    visible: !!reddit.loginUrl
                    placeholderText: qsTr("Paste full callback URL if needed")
                    echoMode: TextInput.Password
                    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                    onAccepted: finishLogin.clicked()
                }
                Button {
                    id: finishLogin
                    width: parent.width
                    text: qsTr("Finish sign-in")
                    visible: !!reddit.loginUrl
                    onClicked: { reddit.complete(callback.text); callback.text = "" }
                }
                Button {
                    width: parent.width
                    text: qsTr("Forget client ID and sign out")
                    visible: !!reddit.clientId
                    onClicked: {
                        feed.clear()
                        discussion.clear()
                        reddit.forget()
                        client.text = callback.text = ""
                        app.pageStack.pop()
                        app.mode("Public")
                    }
                }
            }
        }
    }

    AbstractPage {
        id: detail
        title: qsTr("Comments")
        busy: discussion.busy
        onHeaderClicked: comments.positionViewAtBeginning()
        tools: ToolBarLayout {
            ToolIcon {
                platformIconId: "toolbar-back"
                onClicked: { discussion.cancel(); app.pageStack.pop() }
            }
            ToolIcon {
                platformIconId: "toolbar-refresh"
                enabled: !discussion.busy
                onClicked: discussion.load(app.threadPath)
            }
            ToolIcon { platformIconId: "toolbar-view-menu"; onClicked: threadMenu.open() }
        }
        Entries {
            id: comments
            anchors.fill: parent
            reader: discussion
            route: app.threadPath
            stock: app.apiMode
            isThread: true
        }
        Menu {
            id: threadMenu
            MenuLayout {
                MenuItem { text: qsTr("Open in browser"); onClicked: Qt.openUrlExternally("https://www.reddit.com" + app.threadPath) }
                MenuItem { text: qsTr("Refresh comments"); onClicked: discussion.load(app.threadPath) }
            }
        }
    }
}
