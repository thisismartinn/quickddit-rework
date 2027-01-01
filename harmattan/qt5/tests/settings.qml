import QtQuick 2.0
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
    Constant { id: constant }
    Binding { target: theme; property: "inverted"; value: true }
    RedditSettings {
        id: prefs
        objectName: "prefs"
        currentSource: "Public"
        onSourceChosen: currentSource = sourceKey
    }
}
