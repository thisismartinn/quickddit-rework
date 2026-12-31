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
import com.nokia.meego 2.0

MouseArea {
    id: listItem

    default property alias content: contentItem.children
    implicitWidth: ListView.view ? ListView.view.width : (parent ? parent.width : 0)

    Image {
        id: highlight
        anchors.fill: parent
        visible: listItem.pressed
        source: !theme.inverted ? "image://theme/meegotouch-panel-background-pressed"
                                       : "image://theme/meegotouch-panel-inverted-background-pressed"
    }

    Item {
        id: contentItem
        height: parent.height; width: parent.width
    }
}
