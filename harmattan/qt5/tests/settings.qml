import QtQuick 2.15
import com.nokia.meego 2.0
import ".."

PageStackWindow {
    id: app
    initialPage: prefs
    showStatusBar: pageStack.currentPage !== viewer
    showToolBar: pageStack.currentPage !== viewer
    PhotoPage { id: viewer; objectName: "viewer" }
    function showPhoto() {
        viewer.address = reddit.loginQr()
        pageStack.push(viewer)
    }
    Page {
        id: thread
        orientationLock: PageOrientation.LockPortrait
        Entries {
            id: comments
            anchors.fill: parent
            stock: true
            isThread: true
            reader: QtObject {
                property var rows: threadRows
                property bool collapseReplies: true
                property bool busy: false
                property bool more: false
                property string message: ""
            }
        }
    }
    function showThread() { pageStack.push(thread) }
    function branchMask() {
        var mask = 0
        for (var i=1; i<=4; ++i) {
            var row = comments.itemAtIndex(i)
            if (row && row.item && row.height > 0) mask |= 1 << (i-1)
        }
        return mask
    }
    function expandParent() { comments.itemAtIndex(1).item.toggleBranch() }
    function hideChild() { comments.itemAtIndex(2).item.toggleBranch() }
    Constant { id: constant }
    Binding { target: theme; property: "inverted"; value: true }
    RedditSettings {
        id: prefs
        objectName: "prefs"
        currentSource: "Public"
        onSourceChosen: currentSource = sourceKey
    }
}
