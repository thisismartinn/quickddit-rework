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
    function mode(name, frontPage) {
        feed.clear()
        searchReader.clear()
        discussion.clear()
        threadPath = ""
        community = frontPage ? "" : feed.lastCommunity()
        sourceName = name
        feed.api = discussion.api = apiMode
        feed.redlib = discussion.redlib = name === "Redlib"
        feed.desktop = discussion.desktop = name === "Desktop"
        feed.offline = discussion.offline = name === "Saved"
        feed.rememberSource(name)
        refresh("")
    }
    function openThread(path) {
        threadPath = path
        discussion.load(path)
        comments.positionViewAtBeginning()
        app.pageStack.push(detail)
    }
    function selectSource(name) {
        Qt.inputMethod.hide()
        app.pageStack.pop(home)
        mode(name)
    }
    function setup() {
        settings.reset()
        app.pageStack.push(settings)
    }
    Component.onCompleted: mode(feed.startupSource(!!reddit.clientId))

    Connections {
        target: reddit
        function onForgotten() {
            app.selectSource("Public")
        }
    }

    AbstractPage {
        id: home
        title: (app.community ? "r/" + app.community : qsTr("Front Page")) + " · " + app.section + " · " + app.sourceName
        busy: feed.busy
        onHeaderClicked: posts.positionViewAtBeginning()
        tools: ToolBarLayout {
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
            ToolIcon { platformIconId: "toolbar-view-menu"; onClicked: actions.open() }
        }
        Entries {
            id: posts
            anchors.fill: parent
            reader: feed
            stock: app.apiMode
            route: app.listing
            showSettings: true
            onRequestSettings: app.pageStack.push(preferences)
            onSelected: app.openThread(path)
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
                MenuItem {
                    text: qsTr("Search posts")
                    visible: app.apiMode
                    onClicked: {
                        searchPage.localOnly = !!app.community
                        app.pageStack.push(searchPage)
                    }
                }
                MenuItem { text: qsTr("Settings"); onClicked: app.pageStack.push(preferences) }
            }
        }
    }

    AbstractPage {
        id: preferences
        title: qsTr("Settings")
        tools: ToolBarLayout {
            ToolIcon { anchors.left: parent.left; platformIconId: "toolbar-back"; onClicked: app.pageStack.pop() }
        }
        Flickable {
            anchors.fill: parent
            clip: true
            contentHeight: choices.height + 32
            Column {
                id: choices
                x: 16
                y: 16
                width: parent.width - 32
                spacing: 12
                Label {
                    width: parent.width
                    font.bold: true
                    text: qsTr("Reading source") + " · " + app.sourceName
                }
                Button { width: parent.width; text: qsTr("Reddit API settings"); onClicked: app.setup() }
                Label {
                    width: parent.width
                    font.pixelSize: 22
                    text: reddit.signedIn ? qsTr("Signed in to Reddit") :
                          reddit.clientId ? qsTr("Installed app configured") : qsTr("Requires a Reddit client ID")
                }
                Label { text: qsTr("Other sources"); font.bold: true; width: parent.width }
                Button { width: parent.width; text: qsTr("Public Reddit pages"); onClicked: app.selectSource("Public") }
                Button { width: parent.width; text: qsTr("Redlib · third party"); onClicked: confirmRedlib.open() }
                Button { width: parent.width; text: qsTr("Saved pages · offline"); onClicked: app.selectSource("Saved") }
                Button { width: parent.width; text: qsTr("Desktop login · SSH"); onClicked: app.selectSource("Desktop") }
            }
        }
        QueryDialog {
            id: confirmRedlib
            titleText: qsTr("Use Redlib?")
            message: qsTr("redlib.hbubli.cc will see your IP address and the pages you read. No Reddit credentials are sent.")
            acceptButtonText: qsTr("Use Redlib")
            rejectButtonText: qsTr("Cancel")
            onAccepted: app.selectSource("Redlib")
        }
    }

    AbstractPage {
        id: searchPage
        title: qsTr("Search posts")
        busy: searchReader.busy
        property bool localOnly: false
        property bool submitted: false
        property string route: "/"
        tools: ToolBarLayout {
            ToolIcon {
                anchors.left: parent.left
                platformIconId: "toolbar-back"
                onClicked: {
                    searchReader.clear()
                    keywords.text = ""
                    app.pageStack.pop()
                }
            }
        }
        Column {
            id: searchForm
            x: 16
            y: 8
            width: parent.width - 32
            spacing: 8
            TextField {
                id: keywords
                width: parent.width
                placeholderText: qsTr("Search for posts")
                maximumLength: 256
                onTextChanged: { searchPage.submitted = false; searchReader.clear() }
                onAccepted: if (runSearch.enabled) runSearch.clicked()
            }
            Row {
                width: parent.width
                spacing: 8
                Button {
                    width: parent.width - runSearch.width - 8
                    enabled: !!app.community
                    text: searchPage.localOnly ? "r/" + app.community : qsTr("All Reddit")
                    onClicked: {
                        searchPage.submitted = false
                        searchPage.localOnly = !searchPage.localOnly
                        searchReader.clear()
                    }
                }
                Button {
                    id: runSearch
                    width: 144
                    text: qsTr("Search")
                    enabled: !!keywords.text.trim() && !searchReader.busy
                    onClicked: {
                        Qt.inputMethod.hide()
                        var sub = searchPage.localOnly ? app.community : ""
                        searchPage.route = sub ? "/r/" + sub + "/" : "/"
                        searchPage.submitted = true
                        searchReader.search(sub, keywords.text)
                        results.positionViewAtBeginning()
                    }
                }
            }
        }
        Entries {
            id: results
            anchors { top: searchForm.bottom; topMargin: 12; left: parent.left; right: parent.right; bottom: parent.bottom }
            reader: searchReader
            stock: true
            route: searchPage.route
            visible: searchPage.submitted
            onSelected: app.openThread(path)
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

    RedditSettings {
        id: settings
        onLeave: app.pageStack.pop()
        onUseApi: {
            Qt.inputMethod.hide()
            app.pageStack.pop(home)
            app.mode("API", frontPage)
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
