/*
    Quickddit - Reddit client for mobile phones
    Copyright (C) 2014  Dickson Leong
    Copyright (C) 2015  Sander van Grieken

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see [http://www.gnu.org/licenses/].
*/

import QtQuick 2.0
import com.nokia.meego 2.0

Item {
    id: commentDelegate

    property var comment: modelData
    property bool folded: false
    property bool repliesHidden: false
    signal toggleBranch()
    width: ListView.view ? ListView.view.width : parent.width
    height: mainItem.height

    Row {
        id: lineRow
        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }

        Repeater {
            model: comment.depth || 0

            Item {
                anchors { top: parent.top; bottom: parent.bottom }
                width: constant.commentRepliesIndentWidth

                Rectangle {
                    anchors { top: parent.top; bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
                    width: 2
                    color: {
                        switch (index) {
                        case 0: case 1: case 2: case 3: case 4:
                        case 5: case 6: case 7: case 8:
                            return constant.commentRepliesColor[index];
                        default: return constant.commentRepliesColor[9];
                        }
                    }
                }
            }
        }
    }

    ListItem {
        id: mainItem
        anchors { left: lineRow.right; right: parent.right }
        height: mainColumn.height + 2 * constant.paddingMedium
        Column {
            id: mainColumn
            anchors {
                left: parent.left; right: parent.right; margins: constant.paddingMedium
                verticalCenter: parent.verticalCenter
            }
            spacing: constant.paddingSmall

            Row {
                visible: comment.isArchived || comment.isSticky || comment.gilded > 0
                spacing: constant.paddingLarge

                Bubble {
                    visible: !!comment.isArchived
                    font.pixelSize: constant.fontSizeSmall
                    text: "Archived"
                }
                Bubble {
                    visible: !!comment.isSticky
                    font.pixelSize: constant.fontSizeSmall
                    color: "green"
                    text: "Stickied"
                }
                Bubble {
                    visible: !!comment.gilded > 0
                    font.pixelSize: constant.fontSizeSmall
                    color: "gold"
                    text: "Gilded"
                }
            }

            Item {
                id: authorTextWrapper
                anchors { left: parent.left; right: parent.right }
                height: scoreLoader.height

                Text {
                    id: commentAuthorText
                    anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                    font.pixelSize: constant.fontSizeDefault
                    color: mainItem.enabled ? constant.colorLight : constant.colorDisabled
                    font.bold: true
                    font.italic: comment.author.split(" ").length > 1
                    textFormat: Text.PlainText
                    text: comment.author
                }

                Loader {
                    id: scoreLoader
                    anchors { left: commentAuthorText.right; leftMargin: constant.paddingSmall }
                    sourceComponent: comment.isScoreHidden ? scoreHiddenComponent : scoreValueComponent

                    Component {
                        id: scoreValueComponent

                        Text {
                            font.pixelSize: constant.fontSizeDefault
                            color: {
                                if (!mainItem.enabled)
                                    return constant.colorDisabled;
                                if (comment.likes > 0)
                                    return constant.colorLikes;
                                else if (comment.likes < 0)
                                    return constant.colorDislikes;
                                else
                                    return constant.colorMid;
                            }
                            text: comment.score + " pts"
                        }
                    }

                    Component {
                        id: scoreHiddenComponent
                        Text {
                            font.pixelSize: constant.fontSizeDefault
                            color: mainItem.enabled ? constant.colorMid : constant.colorDisabled
                            text: "[score hidden]"
                        }
                    }
                }

                Text {
                    anchors {
                        left: scoreLoader.right
                        right: parent.right
                        verticalCenter: parent.verticalCenter
                        margins: constant.paddingSmall
                    }
                    font.pixelSize: constant.fontSizeDefault
                    color: mainItem.enabled ? constant.colorMid : constant.colorDisabled
                    elide: Text.ElideRight
                    text: " · " + comment.created
                }
            }

            Text {
                id: commentBodyText
                anchors { left: parent.left; right: parent.right }
                font.pixelSize: constant.fontSizeDefault
                color: mainItem.enabled ? constant.colorLight : constant.colorDisabled
                wrapMode: Text.Wrap
                visible: !commentDelegate.folded
                textFormat: comment.formatted ? Text.StyledText : Text.PlainText
                text: comment.formatted || comment.body
                linkColor: "#79caff"
                onLinkActivated: if (link.indexOf("https://") === 0) Qt.openUrlExternally(link)

            }
            Text {
                visible: comment.replyCount > 0
                font.pixelSize: 21
                color: "#79caff"
                text: !commentDelegate.repliesHidden ? qsTr("Hide replies") :
                      comment.replyCount === 1 ? qsTr("Show 1 reply") : qsTr("Show %1 replies").arg(comment.replyCount)
            }
        }

        onClicked: {
            if (comment.replyCount > 0) commentDelegate.toggleBranch()
            else commentDelegate.folded = !commentDelegate.folded
        }

        Rectangle {
            id: savedRect
            anchors.fill: parent
            color: constant.colorLight
            visible: comment.saved
            opacity: 0.1
        }

        Image {
            visible: comment.saved
            anchors {
                right: parent.right
                top: parent.top
                topMargin: 5
                rightMargin: 5
            }
            source: "image://theme/icon-s-common-favorite-mark" + (theme.inverted ? "-inverse" : "")
        }

    }

}
