import QtQuick 2.0
import com.nokia.meego 2.0

ListView {
    id: list
    property var reader
    property string route
    property bool stock: false
    property bool isThread: false
    property bool showSettings: false
    signal requestSettings()
    signal openPhoto(var galleryItem)
    signal selected(string path, string postTitle)
    clip: true
    property var folds: ({})
    onModelChanged: folds = ({})
    function nextParent() {
        cancelFlick()
        var first = indexAt(width / 2, Math.max(originY, contentY) + 1)
        if (first < 0 || (atYEnd && !atYBeginning)) return false
        var rows = model
        for (var i = first + 1; i < count; ++i) {
            if (rows[i].depth !== 0) continue
            positionViewAtIndex(i, ListView.Beginning)
            return true
        }
        return false
    }
    function collapsed(row, topLevel) {
        return folds[row] === undefined ? topLevel && reader.collapseReplies : folds[row]
    }
    function hidden(parents) {
        if (!parents) return false
        for (var i = 0; i < parents.length; ++i)
            if (collapsed(parents[i], i === 0)) return true
        return false
    }
    function toggle(row, topLevel) {
        var value = !collapsed(row, topLevel)
        folds[row] = value
        foldsChanged()
    }
    model: reader.rows
    delegate: stock ? (isThread ? threadRow : postRow) : basicRow
    Component {
        id: postRow
        LinkDelegate {
            visited: !!readingList.visited[post.path]
            onClicked: list.selected(post.path, post.title)
        }
    }
    Component {
        id: threadRow
        Loader {
            width: list.width
            property var entry: modelData
            property int rowIndex: index
            active: index === 0 || !list.hidden(entry.parents)
            height: item ? (index === 0 ? item.implicitHeight : item.height) : 0
            sourceComponent: index === 0 ? threadHeader : replyRow
        }
    }
    Component {
        id: replyRow
        CommentDelegate {
            comment: entry
            repliesHidden: list.collapsed(rowIndex, entry.depth === 0)
            onToggleBranch: list.toggle(rowIndex, entry.depth === 0)
        }
    }
    Component {
        id: threadHeader
        Column {
            width: list.width
            spacing: 8
            LinkDelegate { width: list.width; post: entry; expanded: true }
            PostImages {
                x: 12
                width: list.width - 24
                post: entry
                onOpenPhoto: list.openPhoto(galleryItem)
            }
            Text {
                wrapMode: Text.Wrap
                color: constant.colorLight
                font.pixelSize: constant.fontSizeDefault
                x: 12
                width: list.width - 24
                textFormat: entry.formatted ? Text.StyledText : Text.PlainText
                text: entry.formatted || entry.body
                linkColor: "#79caff"
                onLinkActivated: if (link.indexOf("https://") === 0) Qt.openUrlExternally(link)
                visible: text.length > 0
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: !entry.isSelfPost && !!entry.url
                text: qsTr("Open link")
                onClicked: Qt.openUrlExternally(entry.url)
            }
        }
    }
    Component {
        id: basicRow
        Item {
            width: list.width
            height: Math.max(80, content.height + 28)
            opacity: touch.pressed ? 0.55 : 1
            Column {
                id: content
                x: 16
                y: 12
                width: parent.width - 32
                spacing: 6
                Label {
                    width: parent.width
                    visible: text.length > 0
                    textFormat: Text.PlainText
                    color: !list.isThread && readingList.visited[modelData.path] ? "#99999e" : constant.colorLight
                    text: modelData.title
                    font.pixelSize: 26
                    font.bold: true
                    lineHeight: 1.3
                }
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    text: modelData.author || qsTr("Unknown author")
                    font.pixelSize: 22
                    opacity: 0.7
                }
                Label {
                    width: parent.width
                    visible: !!text
                    color: "#ff995e"
                    font.pixelSize: 21
                    text: {
                        var parts = []
                        if (modelData.score !== undefined)
                            parts.push(modelData.score + (modelData.score === 1 ? " point" : " points"))
                        if (modelData.commentsCount !== undefined)
                            parts.push(modelData.commentsCount + (modelData.commentsCount === 1 ? " comment" : " comments"))
                        return parts.join("  ·  ")
                    }
                }
                Label {
                    width: parent.width
                    visible: text.length > 0
                    textFormat: Text.PlainText
                    text: modelData.body
                    font.pixelSize: 24
                    lineHeight: 1.3
                }
                Button {
                    visible: list.isThread && modelData.url.length > 0
                    text: qsTr("Open link")
                    onClicked: Qt.openUrlExternally(modelData.url)
                }
            }
            MouseArea {
                id: touch
                anchors.fill: parent
                enabled: !list.isThread
                onClicked: list.selected(modelData.path, modelData.title)
            }
        }
    }
    footer: Column {
        width: list.width
        spacing: 16
        BusyIndicator {
            anchors.horizontalCenter: parent.horizontalCenter
            running: list.reader.busy
            visible: running
        }
        Label {
            x: 16
            width: parent.width - 32
            textFormat: Text.PlainText
            visible: !list.reader.busy && text.length > 0
            text: list.reader.message || (list.count ? "" : qsTr("No public entries found."))
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: list.showSettings && !list.reader.busy && !list.count
            text: qsTr("Settings")
            onClicked: list.requestSettings()
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !list.reader.busy && (list.reader.more || list.reader.message.length || !list.count)
            text: list.reader.more ? qsTr("Load more") : qsTr("Try again")
            onClicked: list.reader.load(list.route, list.reader.more)
        }
    }
    ScrollDecorator { flickableItem: list }
}
