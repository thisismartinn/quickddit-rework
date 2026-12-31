import QtQuick 2.0
import com.nokia.meego 2.0

PageStackWindow {
    id: app
    initialPage: home
    property bool viaRedlib: false
    property bool paired: false
    property bool savedPages: false
    property string community: feed.lastCommunity()
    property string sortPath: ""
    property string listing: "/r/" + community + "/" + sortPath
    property string threadPath: ""

    Component.onCompleted: {
        viaRedlib = feed.useRedlibOnStart()
        feed.redlib = discussion.redlib = viaRedlib
        feed.load(listing)
    }
    Binding { target: theme; property: "inverted"; value: true }

    function mode(saved, desktop, useRedlib) {
        if ((paired && !desktop) || (savedPages && !saved)) {
            community = feed.lastCommunity()
            field.text = community
        }
        feed.clear()
        discussion.clear()
        threadPath = ""
        viaRedlib = !!useRedlib
        feed.redlib = discussion.redlib = viaRedlib
        if (!saved && !desktop)
            feed.rememberRedlib(viaRedlib)
        savedPages = saved
        paired = desktop
        feed.offline = discussion.offline = saved
        feed.desktop = discussion.desktop = desktop
        refresh("")
    }

    function refresh(sort) {
        sortPath = sort
        feed.load(listing)
        posts.positionViewAtBeginning()
    }

    QueryDialog {
        id: confirmRedlib
        titleText: qsTr("Use Redlib?")
        message: qsTr("redlib.hbubli.cc will see your IP address and which communities and threads you read. Quickddit will remember this choice. Choose Use public pages to switch back.")
        acceptButtonText: qsTr("Use Redlib")
        rejectButtonText: qsTr("Cancel")
        onAccepted: app.mode(false, false, true)
    }

    Page {
        id: home
        tools: ToolBarLayout {
            ToolIcon {
                anchors.right: parent.right
                iconId: "toolbar-view-menu"
                onClicked: actions.open()
            }
        }

        Row {
            id: header
            x: 16
            width: parent.width - 32
            height: 80
            spacing: 12
            TextField {
                id: field
                width: parent.width - go.width - parent.spacing
                anchors.verticalCenter: parent.verticalCenter
                placeholderText: qsTr("Subreddit")
                text: app.community
                maximumLength: 35
                inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                onAccepted: if (go.enabled) go.openFeed()
            }
            Button {
                id: go
                width: 112
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Open")
                enabled: /^(\/?r\/)?[a-zA-Z0-9_]{1,32}$/.test(field.text.trim())
                function openFeed() {
                    app.community = field.text.trim().replace(/^\/?r\//, "")
                    posts.forceActiveFocus()
                    Qt.inputMethod.hide()
                    app.refresh(app.sortPath)
                }
                onClicked: openFeed()
            }
        }
        Label {
            id: caption
            anchors.top: header.bottom
            x: 16
            width: parent.width - 32
            height: 46
            font.pixelSize: 22
            elide: Text.ElideRight
            wrapMode: Text.NoWrap
            text: !go.enabled ? qsTr("Enter a subreddit name") :
                  "r/" + app.community + "  ·  " +
                  (app.viaRedlib ? "Redlib · " : "") +
                  (app.paired ? qsTr("Desktop") + " · " : "") +
                  (app.savedPages ? qsTr("Saved pages") : app.sortPath === "" ? qsTr("Hot") : app.sortPath === "new/" ? qsTr("New") : qsTr("Top"))
        }
        Entries {
            id: posts
            anchors { top: caption.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
            reader: feed
            offerRedlib: !app.viaRedlib && !app.paired && !app.savedPages
            onRequestRedlib: confirmRedlib.open()
            route: app.listing
            onSelected: {
                app.threadPath = path
                discussion.load(path)
                comments.positionViewAtBeginning()
                app.pageStack.push(detail)
            }
        }
        Menu {
            id: actions
            MenuLayout {
                MenuItem {
                    text: app.viaRedlib ? qsTr("Use public pages") : qsTr("Use Redlib")
                    onClicked: {
                        if (app.viaRedlib) app.mode(false, false, false)
                        else confirmRedlib.open()
                    }
                }
                MenuItem { visible: !app.savedPages && app.sortPath !== ""; text: qsTr("Show hot posts"); onClicked: app.refresh("") }
                MenuItem { visible: !app.savedPages && app.sortPath !== "new/"; text: qsTr("Show new posts"); onClicked: app.refresh("new/") }
                MenuItem { visible: !app.savedPages && app.sortPath !== "top/"; text: qsTr("Show top posts"); onClicked: app.refresh("top/") }
                MenuItem {
                    text: app.savedPages ? qsTr("Read online") : qsTr("Read saved pages")
                    onClicked: app.mode(!app.savedPages, false, app.savedPages && feed.useRedlibOnStart())
                }
                MenuItem {
                    text: app.paired ? qsTr("Use public pages") : qsTr("Desktop login")
                    onClicked: app.mode(false, !app.paired, false)
                }
            }
        }

    }

    Page {
        id: detail
        tools: ToolBarLayout {
            ToolIcon {
                anchors.left: parent.left
                iconId: "toolbar-back"
                onClicked: {
                    discussion.cancel()
                    app.pageStack.pop()
                }
            }
            ToolIcon {
                anchors.right: parent.right
                iconId: "toolbar-view-menu"
                onClicked: threadMenu.open()
            }
        }
        Entries {
            id: comments
            anchors.fill: parent
            reader: discussion
            route: app.threadPath
            isThread: true
        }
        Menu {
            id: threadMenu
            MenuLayout {
                MenuItem { text: qsTr("Refresh comments"); onClicked: discussion.load(app.threadPath) }
                MenuItem { text: qsTr("Open in browser"); onClicked: Qt.openUrlExternally("https://www.reddit.com" + app.threadPath) }
            }
        }
    }
}
