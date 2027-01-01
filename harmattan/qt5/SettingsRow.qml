import QtQuick 2.0

ListItem {
    id: row
    property string title
    property string detail
    property string value
    width: parent.width
    height: Math.max(80, labels.height + 28)
    opacity: enabled ? 1 : 0.55
    Column {
        id: labels
        spacing: 4
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 36 - current.width
        Text {
            width: parent.width
            text: row.title
            textFormat: Text.PlainText
            font.pixelSize: 26
            font.bold: true
            color: constant.colorLight
            wrapMode: Text.Wrap
        }
        Text {
            width: parent.width
            visible: !!text
            textFormat: Text.PlainText
            text: row.detail
            font.pixelSize: 22
            color: "#b2b2b4"
            wrapMode: Text.Wrap
        }
    }
    Text {
        id: current
        anchors { right: parent.right; rightMargin: 32; verticalCenter: parent.verticalCenter }
        text: row.value
        textFormat: Text.PlainText
        font.pixelSize: 24
        color: constant.colorLight
    }
    // Centre the shape itself. A font chevron sits below the baseline on Nokia Pure.
    Item {
        anchors { right: parent.right; rightMargin: 4; verticalCenter: parent.verticalCenter }
        width: 20
        height: 20
        rotation: row.value ? 90 : 0
        Repeater {
            model: 2
            Rectangle {
                x: 4
                y: index ? 12 : 4
                width: 12
                height: 4
                radius: 1
                color: "#b2b2b4"
                rotation: index ? -45 : 45
            }
        }
    }
    Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: "#383838" }
}
