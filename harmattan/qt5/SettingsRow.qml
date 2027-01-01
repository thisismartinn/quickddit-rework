import QtQuick 2.0

ListItem {
    id: row
    property string title
    property string detail
    property string value
    width: parent.width
    height: Math.max(80, labels.height + 16)
    opacity: enabled ? 1 : 0.55
    Column {
        id: labels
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
        font.pixelSize: 24
        color: constant.colorLight
    }
    Text {
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        text: row.value ? "⌄" : "›"
        font.pixelSize: 32
        color: "#b2b2b4"
    }
    Rectangle { width: parent.width; height: 1; anchors.bottom: parent.bottom; color: "#383838" }
}
