// SPDX-License-Identifier: Apache-2.0
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Sable.Health

Rectangle {
    id: card
    objectName: "metricCard" + metricId
    required property int metricId
    required property color surface
    required property color ink
    required property color secondary
    required property color accent
    property bool showGraph: true
    readonly property var metric: HealthModel.metric(metricId, HealthModel.sessionActive)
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
            font.pixelSize: card.metricId === 3 || card.metric.multiple === true ? 14 : 25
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
        Canvas {
            id: stepSparkline
            objectName: "stepsSparkline"
            visible: card.showGraph && card.metricId === 0 && points.length === 7
            readonly property var points: HealthModel.sessionActive ? HealthModel.history(0) : []
            width: column.width; height: visible ? 44 : 0
            Accessible.name: qsTr("Steps over seven days, oldest to newest")
            onPointsChanged: requestPaint()
            onWidthChanged: requestPaint()
            onPaint: {
                const ctx = getContext("2d"); ctx.clearRect(0, 0, width, height)
                if (points.length !== 7) return
                const maximum = Math.max(1, Math.max.apply(null, points))
                ctx.fillStyle = card.accent
                for (let i = 0; i < 7; ++i) {
                    const h = points[i] / maximum * (height - 3)
                    ctx.fillRect((i + 0.15) * width / 7, height - h, width / 10, h)
                }
            }
            Connections { target: card; function onAccentChanged() { stepSparkline.requestPaint() } }
        }
        Row {
            id: sleepStrip
            visible: card.showGraph && card.metric.graph === 2
            width: column.width
            height: 20
            spacing: 2
            Repeater {
                id: segments
                model: HealthModel.sleepSegments()
                delegate: Rectangle {
                    required property var modelData
                    width: Math.max(0, (sleepStrip.width - Math.max(0, segments.count - 1) * sleepStrip.spacing) * modelData.duration / modelData.total)
                    height: 18
                    radius: 2
                    color: modelData.stage === 0 ? "#D6A34F" : modelData.stage === 2 ? card.accent :
                           modelData.stage === 3 ? "#8F74C5" : Qt.rgba(card.accent.r, card.accent.g, card.accent.b, 0.35)
                }
            }
        }
        Label {
            visible: card.showGraph && card.metric.graph === 2
            text: qsTr("Reported stage totals · not a timeline")
            color: card.secondary
            wrapMode: Text.WordWrap
            width: column.width
        }
    }
}
