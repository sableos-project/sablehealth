// SPDX-License-Identifier: Apache-2.0
import QtQuick
import QtQuick.Controls

Button {
    id: control
    property color ink: "#12171C"
    property color surface: "#FFFFFF"
    property color accent: "#1A6FA0"
    property bool selected: false
    implicitHeight: 48
    implicitWidth: Math.max(48, contentItem.implicitWidth + 14)
    padding: 7
    focusPolicy: Qt.StrongFocus
    function activateFromKey(event) {
        if (!event.isAutoRepeat)
            control.clicked()
        event.accepted = true
    }
    Keys.priority: Keys.AfterItem
    Keys.onReturnPressed: event => control.activateFromKey(event)
    Keys.onEnterPressed: event => control.activateFromKey(event)
    contentItem: Text {
        text: control.text
        color: control.selected ? (control.accent.g > 0.5 ? "#000000" : "#FFFFFF") : control.ink
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.WordWrap
    }
    background: Rectangle {
        radius: 8
        color: control.selected ? control.accent : control.surface
        border.width: control.activeFocus ? 2 : 0
        border.color: control.selected ? control.ink : control.accent
        opacity: control.down ? 0.8 : 1
    }
}
