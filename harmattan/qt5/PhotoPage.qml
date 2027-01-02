import QtQuick 2.0
import com.nokia.meego 2.0

Page {
    id: viewer
    property string address
    property var inlineGallery: null
    property var photos: []
    property int position: 0
    function openGallery(item) {
        inlineGallery = item
        photos = item.post.photos
        showImage(item.position)
    }
    function showImage(index) {
        if (index < 0 || index >= photos.length) return
        position = index
        reset()
        address = photos[index].large || photos[index].src
        if (inlineGallery) inlineGallery.position = index
    }
    property real zoom: 1
    property real shiftX: 0
    property real shiftY: 0
    clip: true

    function reset() {
        zoom = 1
        shiftX = shiftY = 0
    }
    function bound(value, extent) {
        var limit = Math.max(0, extent / 2)
        return Math.min(limit, Math.max(-limit, value))
    }
    // Keep the image point under the fingers fixed as the pinch center moves.
    function transformAt(factor, fromX, fromY, toX, toY) {
        var next = Math.max(1, Math.min(4, factor))
        var ratio = next / zoom
        shiftX = bound(toX - width/2 - (fromX - width/2 - shiftX) * ratio,
                       photo.paintedWidth * next - width)
        shiftY = bound(toY - height/2 - (fromY - height/2 - shiftY) * ratio,
                       photo.paintedHeight * next - height)
        zoom = next
    }
    onWidthChanged: reset()
    onHeightChanged: reset()
    orientationLock: PageOrientation.Automatic
    onStatusChanged: if (status === PageStatus.Inactive) {
        inlineGallery = null
        photos = []
        position = 0
        address = ""
    }

    Rectangle { anchors.fill: parent; color: "black" }
    Image {
        id: photo
        width: viewer.width
        height: viewer.height
        x: viewer.shiftX
        y: viewer.shiftY
        scale: viewer.zoom
        source: viewer.address
        fillMode: Image.PreserveAspectFit
        sourceSize.width: 1280
        sourceSize.height: 1280
        asynchronous: true
        cache: false
    }
    Label {
        anchors.centerIn: parent
        visible: photo.status !== Image.Ready
        text: photo.status === Image.Error ? qsTr("Image unavailable") : qsTr("Loading image…")
    }
    Timer {
        id: singleTap
        interval: Qt.styleHints.mouseDoubleClickInterval
        onTriggered: closeBar.visible = !closeBar.visible
    }
    PinchArea {
        anchors.fill: parent
        property real startZoom
        property point lastCenter
        onPinchStarted: {
            if (photo.status !== Image.Ready) { pinch.accepted = false; return }
            singleTap.stop()
            startZoom = viewer.zoom
            lastCenter = pinch.center
        }
        onPinchUpdated: {
            viewer.transformAt(startZoom * pinch.scale, lastCenter.x, lastCenter.y,
                               pinch.center.x, pinch.center.y)
            lastCenter = pinch.center
        }
        MouseArea {
            anchors.fill: parent
            property point last
            property bool moved
            property point start
            property bool canSwipe
            onPressed: {
                start = last = Qt.point(mouse.x, mouse.y)
                moved = false
                canSwipe = viewer.zoom === 1 && viewer.photos.length > 1
            }
            onReleased: {
                if (!canSwipe || viewer.zoom !== 1) return
                var dx = mouse.x - start.x
                var dy = mouse.y - start.y
                if (Math.abs(dx) < 64 || Math.abs(dx) < 1.5 * Math.abs(dy)) return
                moved = true
                singleTap.stop()
                viewer.showImage(viewer.position + (dx < 0 ? 1 : -1))
            }
            onPositionChanged: {
                if (!pressed) return
                if (!moved && Math.abs(mouse.x-last.x) + Math.abs(mouse.y-last.y) < 8) return
                moved = true
                singleTap.stop()
                viewer.transformAt(viewer.zoom, last.x, last.y, mouse.x, mouse.y)
                last = Qt.point(mouse.x, mouse.y)
            }
            onClicked: if (!moved) singleTap.restart()
            onDoubleClicked: {
                singleTap.stop()
                if (viewer.zoom > 1) viewer.reset()
                else if (photo.status === Image.Ready)
                    viewer.transformAt(2.5, mouse.x, mouse.y, mouse.x, mouse.y)
            }
        }
    }
    Rectangle {
        id: closeBar
        anchors { left: parent.left; bottom: parent.bottom }
        color: "#99000000"
        width: back.width
        height: back.height
        ToolIcon {
            id: back
            objectName: "closePhoto"
            platformIconId: "toolbar-back"
            onClicked: if (viewer.status === PageStatus.Active) viewer.pageStack.pop()
        }
    }
    Rectangle {
        visible: closeBar.visible && viewer.photos.length > 1
        color: "#99000000"
        anchors { right: parent.right; bottom: parent.bottom }
        width: counter.width + 32
        height: closeBar.height
        Label {
            id: counter
            anchors.centerIn: parent
            text: (viewer.position + 1) + " / " + viewer.photos.length
        }
    }
    onAddressChanged: { singleTap.stop(); reset(); closeBar.visible = true }
}
