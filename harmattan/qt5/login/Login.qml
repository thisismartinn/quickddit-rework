import QtQuick 1.1
import com.nokia.meego 1.0
import com.webmee 1.0

PageStackWindow {
    id: root
    showToolBar: false
    initialPage: login
    property bool failed: false
    property bool ready: false
    Component.onCompleted: theme.inverted = true
    Page {
        id: login
        orientationLock: PageOrientation.LockPortrait
        Rectangle {
            id: bar
            width: parent.width
            height: 74
            color: "#161616"
            Button {
                width: 124
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Cancel")
                onClicked: Qt.quit()
            }
            Label {
                anchors.centerIn: parent
                width: parent.width - 256
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideMiddle
                textFormat: Text.PlainText
                text: root.ready ? engine.url.split("/")[2] || "Reddit" : qsTr("Starting…")
                font.pixelSize: 24
                color: "white"
            }
            Button {
                width: 124
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Retry")
                enabled: root.ready
                onClicked: { root.failed = false; engine.load(approvalUrl) }
            }
            Rectangle {
                anchors.bottom: parent.bottom
                height: 4
                color: "#ff642b"
                width: parent.width * engine.loadProgress
                visible: engine.loading
            }
        }
        WebView {
            objectName: "reddit"
            anchors { left: parent.left; right: parent.right; top: bar.bottom; bottom: parent.bottom }
        }
        Label {
            anchors.centerIn: parent
            visible: root.failed
            width: parent.width - 40
            text: qsTr("Reddit could not load. Retry or cancel to use the system browser.")
            wrapMode: Text.Wrap
            color: "#cf4200"
        }
        // The system input method needs a focusable Qt item. Forward commits to
        // WebKit and disable suggestions, auto-capitalization and cleartext echo.
        TextInput {
            id: input
            opacity: 0
            width: 1
            height: 1
            echoMode: TextInput.Password
            inputMethodHints: Qt.ImhHiddenText | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
            property int sent: 0
            onTextChanged: {
                if (text.length > sent) engine.sendText(text.substring(sent))
                sent = text.length
            }
            function forward(event, down) {
                var key = event.key === Qt.Key_Backspace ? 0xff08 :
                    (event.key === Qt.Key_Return || event.key === Qt.Key_Enter ? 0xff0d : 0)
                if (key) { event.accepted = true; engine.sendKey(key, down) }
            }
            Keys.onPressed: forward(event, true)
            Keys.onReleased: forward(event, false)
        }
        Connections {
            target: engine
            onEngineReady: { root.ready = true; engine.load(approvalUrl) }
            onLoadFailed: root.failed = true
            onInputFocusChanged: {
                if (focused) {
                    input.forceActiveFocus()
                    input.openSoftwareInputPanel()
                } else {
                    input.closeSoftwareInputPanel()
                    input.focus = false
                    input.text = ""
                }
            }
        }
    }
}
