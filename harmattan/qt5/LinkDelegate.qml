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

    property bool expanded: false
    property bool visited: false
    property var post: modelData
    property bool showSubreddit: true

    height: content.height + 24

    function number(value) {
        return Number(value).toLocaleString(Qt.locale("en_US"), "f", 0)
    }

    Column {
        id: content
        x: 16
        y: 12
        width: parent.width - 32
        spacing: 6
        Flow {
            width: parent.width
            spacing: 12
            Text {
                visible: showSubreddit && !!post.subreddit
                text: "r/" + post.subreddit
                textFormat: Text.PlainText
                font.pixelSize: constant.fontSizeXSmall
                color: "#b2b2b4"
            }
            Repeater {
                model: [post.flairText, post.isSticky ? "Sticky" : "", post.isNSFW ? "NSFW" : "",
                        post.spoiler ? "Spoiler" : "", post.isPromoted ? "Promoted" : "",
                        post.gilded > 0 ? "Gilded" : "", post.isArchived ? "Archived" : ""]
                Bubble {
                    visible: !!text
                    text: modelData || ""
                    font.pixelSize: constant.fontSizeXSmall
                    color: index === 2 ? "#ff8b60" : constant.colorLight
                    width: Math.min(implicitWidth, content.width - 10)
                    wrapMode: Text.Wrap
                }
            }
        }
        Item {
            width: parent.width
            height: Math.max(details.height, thumbnail.height)
            Column {
                id: details
                width: parent.width - (thumbnail.width ? thumbnail.width + 12 : 0)
                spacing: 4
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    elide: Text.ElideRight
                    maximumLineCount: expanded ? 2147483647 : 3
                    font.pixelSize: constant.fontSizeDefault
                    font.bold: true
                    color: delegate.visited ? "#99999e" : constant.colorLight
                    textFormat: Text.PlainText
                    text: post.title
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    font.pixelSize: constant.fontSizeXSmall
                    font.bold: true
                    color: "#e0e1e2"
                    textFormat: Text.PlainText
                    text: (post.author || "[deleted]") + (post.created ? " ⋅ " + post.created : "")
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    font.pixelSize: constant.fontSizeXSmall
                    textFormat: Text.StyledText
                    color: "#e0e1e2"
                    text: {
                        var score = post.isScoreHidden ? qsTr("Score hidden") :
                            number(post.score) + (post.score === 1 ? qsTr(" point") : qsTr(" points"))
                        var colorCode = post.likes < 0 ? constant.colorDislikes : constant.colorLikes
                        return "<font color='" + colorCode + "'>" + score + "</font>" +
                            (post.commentsCount >= 0 ? " ⋅ " + number(post.commentsCount) +
                            (post.commentsCount === 1 ? qsTr(" comment") : qsTr(" comments")) : "")
                    }
                }
            }
            Image {
                id: thumbnail
                anchors.right: parent.right
                width: !expanded && post.thumbnailUrl ? 96 : 0
                height: width
                fillMode: Image.PreserveAspectFit
                sourceSize.width: 96
                source: width ? post.thumbnailUrl : ""
                asynchronous: true
                MouseArea {
                    anchors.fill: parent
                    enabled: !(post.photos && post.photos.length) && !post.isSelfPost && !!post.url
                    onClicked: Qt.openUrlExternally(post.url)
                }
            }
        }
    }
    Rectangle {
        anchors.bottom: parent.bottom
        x: 16
        width: parent.width - 32
        height: 1
        color: "#383838"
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
