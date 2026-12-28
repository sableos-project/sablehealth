// SPDX-License-Identifier: Apache-2.0
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Sable.Health

Rectangle {
    id: card
    objectName: "metricCard" + metricId
    required property int metricId
    required property bool demo
    required property color surface
    required property color ink
    required property color secondary
    required property color accent
    property bool showGraph: true
    readonly property var metric: HealthModel.metric(metricId, demo, HealthModel.sessionActive)
    radius: 12
    color: surface
    implicitHeight: column.implicitHeight + 20
    implicitWidth: 140
    Accessible.role: Accessible.StaticText
    Accessible.name: metric.name + ": " + metric.value + ", " + metric.detail

    Column {
        id: column
        x: 10
        y: 10
        width: Math.max(0, card.width - 20)
        spacing: 4

        Label {
            textFormat: Text.PlainText
            text: card.metric.name
            color: card.secondary
            wrapMode: Text.WordWrap
            width: column.width
        }
        Label {
            objectName: "metricValue"
            textFormat: Text.PlainText
            text: card.metric.value
            color: card.ink
            font.pixelSize: (card.metricId === 3 && !card.demo) || card.metric.multiple === true ? 14 : 25
            font.weight: Font.DemiBold
            wrapMode: Text.WordWrap
            width: column.width
        }
        Label {
            objectName: "metricDetail"
            textFormat: Text.PlainText
            text: card.metric.detail
            color: card.secondary
            wrapMode: Text.Wrap
            width: column.width
        }
        Rectangle {
            visible: card.showGraph && card.metric.graph === 1
            width: column.width
            height: 7
            radius: 3
            color: Qt.rgba(card.accent.r, card.accent.g, card.accent.b, 0.17)
            Rectangle {
                width: parent.width * 7420 / 9000
                height: parent.height
                color: card.accent
                radius: 3
            }
        }
        Row {
            id: sleepStrip
            visible: card.showGraph && card.metric.graph === 2
            width: column.width
            height: 20
            spacing: 2
            Repeater {
                id: segments
                model: HealthModel.sleepSegments(card.demo)
                delegate: Rectangle {
                    required property var modelData
                    width: Math.max(0, (sleepStrip.width - Math.max(0, segments.count - 1) * sleepStrip.spacing) * modelData.duration / modelData.total)
                    height: 18
                    radius: 2
                    color: modelData.stage === 2 ? card.accent :
                           modelData.stage === 3 ? "#8F74C5" : Qt.rgba(card.accent.r, card.accent.g, card.accent.b, 0.35)
                }
            }
        }
        Label {
            visible: card.showGraph && card.metric.graph === 2
            text: card.demo ? qsTr("Light 4h 42m · Deep 1h 24m · REM 1h 36m · Demo") : qsTr("Reported stage totals · not a timeline")
            color: card.secondary
            wrapMode: Text.WordWrap
            width: column.width
        }
    }
}
