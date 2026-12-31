/*
    Quickddit - Reddit client for mobile phones
    Copyright (C) 2014  Dickson Leong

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

ListItem {
    id: delegate

    property var post: modelData
    property bool showSubreddit: true

    height: Math.max(thumbnail.height, textColumn.height) + (2 * constant.paddingMedium)

    Column {
        id: textColumn
        anchors {
            left: parent.left; right: thumbnail.left; margins: constant.paddingMedium
            verticalCenter: parent.verticalCenter
        }
        height: childrenRect.height
        spacing: constant.paddingSmall

        Row {
            anchors { left: parent.left; right: parent.right }
            spacing: constant.paddingLarge

            Bubble {
                visible: post.flairText !== ""
                maximumLineCount: 1
                width: Math.min(implicitWidth, 140)
                elide: Text.ElideRight
                text: post.flairText
            }
            Bubble {
                color: "green"
                visible: !!post.isSticky
                text: "Sticky"
                font.bold: true
            }

            Bubble {
                color: "red"
                visible: !!post.isNSFW
                text: "NSFW"
                font.bold: true
            }

            Bubble {
                color: "green"
                visible: !!post.isPromoted
                text: "Promoted"
                font.bold: true
            }

            Bubble {
                visible: post.gilded > 0
                text: "Gilded"
                color: "gold"
                font.bold: true
            }

            Bubble {
                visible: !!post.isArchived
                text: "Archived"
            }
        }

        Text {
            id: titleText
            anchors { left: parent.left; right: parent.right }
            wrapMode: Text.Wrap
            elide: Text.ElideRight
            maximumLineCount: 3
            font.pixelSize: constant.fontSizeDefault
            color: constant.colorLight
            font.bold: true
            textFormat: Text.PlainText
            text: post.title + " (" + post.domain + ")"
        }

        Text {
            id: timeAndAuthorText
            anchors { left: parent.left; right: parent.right }
            wrapMode: Text.Wrap
            elide: Text.ElideRight
            maximumLineCount: 2
            font.pixelSize: constant.fontSizeDefault
            color: constant.colorMid
            textFormat: Text.PlainText
            text: "submitted " + post.created + " by " + post.author +
                  (showSubreddit ? " to " + post.subreddit : "")
        }

        Row {
            anchors { left: parent.left; right: parent.right }
            spacing: constant.paddingMedium

            Text {
                font.pixelSize: constant.fontSizeDefault
                color: {
                    if (post.likes > 0)
                        return constant.colorLikes;
                    else if (post.likes < 0)
                        return constant.colorDislikes;
                    else
                        return constant.colorLight;
                }
                text: post.score + " points"
            }

            Text {
                font.pixelSize: constant.fontSizeDefault
                color: constant.colorLight
                text: "·"
            }

            Text {
                font.pixelSize: constant.fontSizeDefault
                color: constant.colorLight
                text: post.commentsCount + " comments"
            }
        }
    }

    Image {
        id: thumbnail
        anchors { right: parent.right; verticalCenter: parent.verticalCenter; rightMargin: constant.paddingMedium }
        width: post.thumbnailUrl ? 96 : 0
        height: width
        fillMode: Image.PreserveAspectFit
        sourceSize.width: 96
        source: post.thumbnailUrl
        asynchronous: true

        MouseArea {
            anchors.fill: parent
            enabled: !post.isSelfPost && !!post.url
            onClicked: Qt.openUrlExternally(post.url)
        }
    }

    Rectangle {
        id: savedRect
        anchors.fill: parent
        color: constant.colorLight
        visible: post.saved
        opacity: 0.1
    }

    Image {
        visible: post.saved
        anchors {
            right: parent.right
            top: parent.top
            topMargin: 5
            rightMargin: 5
        }
        source: "image://theme/icon-s-common-favorite-mark" + (theme.inverted ? "-inverse" : "")
    }

}
