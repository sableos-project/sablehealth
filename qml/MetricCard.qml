// SPDX-License-Identifier: Apache-2.0
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sable.Health

Rectangle {
    id: card
    required property int metricId
    required property bool demo
    required property color surface
    required property color ink
    required property color secondary
    required property color accent
    property bool showGraph: true
    readonly property var metric: HealthModel.metric(metricId, demo)
    radius: 12
    color: surface
    implicitHeight: column.implicitHeight + 20
    implicitWidth: 140
    Accessible.role: Accessible.StaticText
    Accessible.name: metric.name + ": " + metric.value + ", " + metric.detail

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 10
        spacing: 4

        Label {
            text: card.metric.name
            color: card.secondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            text: card.metric.value
            color: card.ink
            font.pixelSize: 25
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Label {
            text: card.metric.detail
            color: card.secondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
        Rectangle {
            visible: card.showGraph && card.metric.graph === 1
            Layout.fillWidth: true
            Layout.preferredHeight: 7
            radius: 3
            color: Qt.rgba(card.accent.r, card.accent.g, card.accent.b, 0.17)
            Rectangle {
                width: parent.width * 7420 / 9000
                height: parent.height
                color: card.accent
                radius: 3
            }
        }
        RowLayout {
            visible: card.showGraph && card.metric.graph === 2
            Layout.fillWidth: true
            Layout.preferredHeight: 20
            spacing: 2
            Repeater {
                model: HealthModel.sleepSegments(card.demo)
                delegate: Rectangle {
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: modelData.duration
                    Layout.preferredHeight: 18
                    radius: 2
                    color: modelData.stage === 2 ? card.accent :
                           modelData.stage === 3 ? "#8F74C5" : Qt.rgba(card.accent.r, card.accent.g, card.accent.b, 0.35)
                }
            }
        }
        Label {
            visible: card.showGraph && card.metric.graph === 2
            text: qsTr("Light 4h 42m · Deep 1h 24m · REM 1h 36m")
            color: card.secondary
            wrapMode: Text.WordWrap
            Layout.fillWidth: true
        }
    }
}
