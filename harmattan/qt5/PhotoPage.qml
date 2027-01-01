import QtQuick 2.0
import com.nokia.meego 2.0

Page {
    id: viewer
    property string address
    orientationLock: PageOrientation.Automatic
    onStatusChanged: if (status === PageStatus.Inactive) address = ""

    Rectangle { anchors.fill: parent; color: "black" }
    Image {
        id: photo
        anchors.fill: parent
        source: viewer.address
        fillMode: Image.PreserveAspectFit
        sourceSize.width: 854
        sourceSize.height: 854
        asynchronous: true
        cache: false
    }
    Label {
        anchors.centerIn: parent
        visible: photo.status !== Image.Ready
        text: photo.status === Image.Error ? qsTr("Image unavailable") : qsTr("Loading image…")
    }
    MouseArea {
        anchors.fill: parent
        onClicked: closeBar.visible = !closeBar.visible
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
    onAddressChanged: closeBar.visible = true
}
