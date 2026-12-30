import QtQuick 2.0
import com.nokia.meego 2.0

PageStackWindow {
    id: app
    initialPage: home
    property bool paired: false
    property bool savedPages: false
    property string community: feed.lastCommunity()
    property string sortPath: ""
    property string listing: "/r/" + community + "/" + sortPath
    property string threadPath: ""

    Binding { target: theme; property: "inverted"; value: true }

    function mode(saved, desktop) {
        if (paired && !desktop) {
            community = feed.lastCommunity()
            field.text = community
        }
        feed.clear()
        discussion.clear()
        threadPath = ""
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
                  (app.paired ? qsTr("Desktop") + " · " : "") +
                  (app.savedPages ? qsTr("Saved pages") : app.sortPath === "" ? qsTr("Hot") : app.sortPath === "new/" ? qsTr("New") : qsTr("Top"))
        }
        Entries {
            id: posts
            anchors { top: caption.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
            reader: feed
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
                MenuItem { visible: !app.savedPages; text: qsTr("Show hot posts"); onClicked: app.refresh("") }
                MenuItem { visible: !app.savedPages; text: qsTr("Show new posts"); onClicked: app.refresh("new/") }
                MenuItem { visible: !app.savedPages; text: qsTr("Show top posts"); onClicked: app.refresh("top/") }
                MenuItem {
                    text: app.savedPages ? qsTr("Read online") : qsTr("Read saved pages")
                    onClicked: app.mode(!app.savedPages, false)
                }
                MenuItem {
                    text: app.paired ? qsTr("Use public pages") : qsTr("Desktop login")
                    onClicked: app.mode(false, !app.paired)
                }
            }
        }
        Component.onCompleted: feed.load(app.listing)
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
