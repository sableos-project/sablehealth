// SPDX-License-Identifier: Apache-2.0
import QtQuick
import QtQuick.Controls
import Sable.Health

ApplicationWindow {
    id: window
    visible: true
    width: 432
    height: 560
    title: qsTr("Sable Health")
    color: content.backgroundColor

    HealthApp {
        id: content
        anchors.fill: parent
    }
}
