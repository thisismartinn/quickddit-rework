import QtQuick 2.0
import com.nokia.meego 2.0

PageStackWindow {
    id: app
    initialPage: home
    showStatusBar: pageStack.currentPage !== viewer
    showToolBar: pageStack.currentPage !== viewer
    PhotoPage { id: viewer }
    Constant { id: constant }
    Binding { target: theme; property: "inverted"; value: true }
    property string sourceName: ""
    property bool apiMode: sourceName === "API"
    property string community: feed.lastCommunity()
    property string sortPath: ""
    property string listing: (community ? "/r/" + community + "/" : "/") + sortPath
    property string threadPath: ""
    property string section: sortPath === "new/" ? "new" : sortPath === "top/" ? "top" : "hot"

    function refresh(sort) {
        sortPath = sort
        feed.load(listing)
        posts.positionViewAtBeginning()
    }
    function clearPages() {
        feed.clear()
        searchReader.clear()
        discussion.clear()
        threadPath = ""
    }
    function mode(name, frontPage) {
        clearPages()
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
    Component.onCompleted: {
        var source = feed.startupSource(!!reddit.clientId)
        mode(source, source === "API" && reddit.saved)
    }

    Connections {
        target: reddit
        function onForgotten() {
            app.selectSource("Public")
        }
    }

    AbstractPage {
        id: home
        title: (app.community ? "r/" + app.community.toLowerCase() : "frontpage") + " - " + app.section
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
            onRequestSettings: app.setup()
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
                MenuItem { text: qsTr("Settings"); onClicked: app.setup() }
            }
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
        currentSource: app.sourceName
        collapseReplies: discussion.collapseReplies
        onToggleReplies: discussion.collapseReplies = !discussion.collapseReplies
        onSourceChosen: app.mode(sourceKey)
        onReloadAfterRemovalChanged: if (reloadAfterRemoval) app.clearPages()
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
            onOpenPhoto: {
                if (app.pageStack.busy || app.pageStack.currentPage !== detail) return
                viewer.address = address
                app.pageStack.push(viewer)
            }
        }
        InfoBanner { id: linkBanner }
        Connections {
            target: discussion
            function onLinkNotice(text) { linkBanner.text = text; linkBanner.show() }
        }
        Menu {
            id: threadMenu
            MenuLayout {
                MenuItem { text: qsTr("Share thread"); onClicked: discussion.shareThread() }
                MenuItem { text: qsTr("Copy link"); onClicked: discussion.copyThread() }
                MenuItem { text: qsTr("Open in browser"); onClicked: Qt.openUrlExternally(discussion.threadLink()) }
                MenuItem { text: qsTr("Refresh comments"); onClicked: discussion.load(app.threadPath) }
            }
        }
    }
}
