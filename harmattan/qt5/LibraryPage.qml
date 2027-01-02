import QtQuick 2.0
import com.nokia.meego 2.0

AbstractPage {
    id: page
    property bool bookmarks: false
    signal selected(string path, string postTitle)
    title: bookmarks ? qsTr("Bookmarks") : qsTr("History")
    onHeaderClicked: threads.positionViewAtBeginning()
    tools: Item {
        anchors.fill: parent
        ToolIcon {
            anchors { left: parent.left; verticalCenter: parent.verticalCenter }
            platformIconId: "toolbar-back"
            onClicked: page.pageStack.pop()
        }
        ToolButton {
            visible: !page.bookmarks
            anchors { horizontalCenter: parent.horizontalCenter; verticalCenter: parent.verticalCenter }
            width: 210
            text: readingList.recording ? qsTr("Pause history") : qsTr("Resume history")
            onClicked: readingList.recording = !readingList.recording
        }
        ToolButton {
            visible: !page.bookmarks
            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
            width: 112
            enabled: threads.count > 0
            text: qsTr("Clear")
            onClicked: confirmClear.open()
        }
    }
    QueryDialog {
        id: confirmClear
        visible: status !== DialogStatus.Closed
        enabled: status === DialogStatus.Open
        titleText: qsTr("Clear history?")
        message: qsTr("This removes the reading history on this phone. Bookmarks will stay.")
        acceptButtonText: qsTr("Clear")
        rejectButtonText: qsTr("Cancel")
        onAccepted: readingList.clearHistory()
    }
    Label {
        width: parent.width - 48
        anchors.centerIn: parent
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        visible: threads.count === 0
        text: page.bookmarks ? qsTr("Open a thread and choose Bookmark in the menu.") :
              readingList.recording ? qsTr("Threads you open will appear here.") : qsTr("History is paused.")
    }
    ListView {
        id: threads
        anchors.fill: parent
        clip: true
        model: page.bookmarks ? readingList.bookmarks : readingList.history
        delegate: ListItem {
            width: threads.width
            height: summary.height + 32
            onClicked: page.selected(modelData.path, modelData.title)
            Column {
                id: summary
                x: 16
                y: 16
                width: parent.width - 32
                spacing: 6
                Text {
                    text: "r/" + modelData.path.split("/")[2]
                    textFormat: Text.PlainText
                    color: "#b2b2b4"
                    font.pixelSize: 21
                }
                Text {
                    width: parent.width
                    text: modelData.title
                    textFormat: Text.PlainText
                    color: constant.colorLight
                    font.pixelSize: constant.fontSizeDefault
                    font.bold: true
                    wrapMode: Text.Wrap
                }
            }
            Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: "#383838" }
        }
        ScrollDecorator { flickableItem: threads }
    }
}
