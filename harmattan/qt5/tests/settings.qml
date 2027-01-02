import QtQuick 2.15
import com.nokia.meego 2.0
import ".."

PageStackWindow {
    id: app
    initialPage: prefs
    showStatusBar: pageStack.currentPage !== viewer
    showToolBar: pageStack.currentPage !== viewer
    PhotoPage { id: viewer; objectName: "viewer" }
    LibraryPage { id: library }
    function showLibrary() { pageStack.push(library) }
    property int inlineIndex: mockGallery.position
    QtObject {
        id: mockGallery
        property int position: 1
        property var post
    }
    function showPhoto() {
        mockGallery.post = {photos: [{src: reddit.loginQr()}, {src: reddit.loginQr()}, {src: reddit.loginQr()}]}
        viewer.openGallery(mockGallery)
        pageStack.push(viewer)
    }
    Page {
        id: thread
        orientationLock: PageOrientation.LockPortrait
        Entries {
            id: comments
            width: parent.width
            height: parent.height
            cacheBuffer: 1200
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
    function prepareJump() {
        comments.height = 70
        comments.positionViewAtIndex(1, ListView.Beginning)
    }
    function jump() { return comments.nextParent() }
    function firstRow() { return comments.indexAt(5, comments.contentY + 1) }
    function showThread() { pageStack.push(thread) }
    function branchMask() {
        if (comments.itemAtIndex(0).height <= 0) return -1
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
