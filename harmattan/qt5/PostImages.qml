import QtQuick 2.0
import com.nokia.meego 2.0

Column {
    id: gallery
    signal openPhoto(string address)
    property var post
    property int position: 0
    property bool revealed: false
    property int count: post && post.photos ? post.photos.length : 0
    property bool showing: count > 0 && (!post.concealed || revealed)
    property var current: showing && position < count ? post.photos[position] : null
    onPostChanged: { position = 0; revealed = false }
    visible: count > 0
    spacing: 8

    Button {
        width: parent.width
        visible: !gallery.showing
        text: post && post.isNSFW ? qsTr("Reveal NSFW images") : qsTr("Reveal spoiler images")
        onClicked: gallery.revealed = true
    }
    Image {
        id: photo
        visible: gallery.showing
        width: parent.width
        height: status === Image.Ready ? Math.min(650, width * implicitHeight / Math.max(1, implicitWidth)) : 100
        source: gallery.current ? gallery.current.src : ""
        asynchronous: true
        cache: false
        sourceSize.width: 480
        sourceSize.height: 800
        fillMode: Image.PreserveAspectFit
        MouseArea {
            anchors.fill: parent
            enabled: photo.status === Image.Ready && !!gallery.current
            onClicked: gallery.openPhoto(gallery.current.large || gallery.current.src)
        }
        Label {
            anchors.centerIn: parent
            visible: photo.status !== Image.Ready
            text: photo.status === Image.Error ? qsTr("Image unavailable") : qsTr("Loading image…")
        }
    }
    Label {
        width: parent.width
        visible: !!text
        textFormat: Text.PlainText
        text: gallery.current ? gallery.current.caption : ""
    }
    Row {
        visible: gallery.showing && gallery.count > 1
        width: parent.width
        Button {
            width: parent.width * 0.36
            text: qsTr("Previous")
            enabled: gallery.position > 0
            onClicked: gallery.position--
        }
        Label {
            width: parent.width * 0.28
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignHCenter
            text: (gallery.position + 1) + " / " + gallery.count
        }
        Button {
            width: parent.width * 0.36
            text: qsTr("Next")
            enabled: gallery.position + 1 < gallery.count
            onClicked: gallery.position++
        }
    }
}
