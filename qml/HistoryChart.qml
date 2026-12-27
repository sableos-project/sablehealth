// SPDX-License-Identifier: Apache-2.0
import QtQml
import QtQuick
import QtQuick.Controls
import Sable.Health

Rectangle {
    id: chart
    required property int series
    required property bool demo
    required property color accent
    required property color surface
    required property color ink
    required property color secondary
    readonly property var samples: HealthModel.sessionActive ? HealthModel.history(series, demo) : HealthModel.history(series, demo)
    implicitHeight: body.implicitHeight + 24
    radius: 12
    color: surface

    Column {
        id: body
        x: 12
        y: 12
        width: Math.max(0, chart.width - 24)
        spacing: 8
        Label {
            width: body.width
            text: chart.series === 0 ? qsTr("Last 7 days · Steps") : qsTr("Last 7 days · Resting heart rate")
            color: chart.ink
            font.bold: true
            wrapMode: Text.WordWrap
        }
        Label {
            visible: chart.samples.length === 0
            width: body.width
            wrapMode: Text.WordWrap
            text: qsTr("No synchronized history")
            color: chart.secondary
        }
        Canvas {
            id: plot
            visible: chart.samples.length === 7
            width: body.width
            height: 80
            Accessible.role: Accessible.Graphic
            Accessible.name: chart.series === 0 ? qsTr("Synthetic steps history") : qsTr("Synthetic resting heart rate history")
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            Connections {
                target: chart
                function onSamplesChanged() { plot.requestPaint() }
                function onAccentChanged() { plot.requestPaint() }
            }
            onPaint: {
                const ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                if (chart.samples.length !== 7)
                    return
                const step = width / 7
                ctx.fillStyle = chart.accent
                ctx.strokeStyle = chart.accent
                ctx.lineWidth = 2
                if (chart.series === 0) {
                    for (let i = 0; i < 7; ++i) {
                        const barHeight = chart.samples[i] / 9000 * (height - 4)
                        ctx.fillRect(i * step + step * 0.2, height - barHeight, step * 0.6, barHeight)
                    }
                } else {
                    ctx.beginPath()
                    for (let i = 0; i < 7; ++i) {
                        const x = (i + 0.5) * step
                        const y = height - 4 - (chart.samples[i] - 55) / 15 * (height - 8)
                        if (i === 0)
                            ctx.moveTo(x, y)
                        else
                            ctx.lineTo(x, y)
                    }
                    ctx.stroke()
                    for (let i = 0; i < 7; ++i) {
                        const x = (i + 0.5) * step
                        const y = height - 4 - (chart.samples[i] - 55) / 15 * (height - 8)
                        ctx.beginPath()
                        ctx.arc(x, y, 3, 0, Math.PI * 2)
                        ctx.fill()
                    }
                }
            }
        }
        Label {
            visible: chart.samples.length === 7
            width: body.width
            text: qsTr("Demo · oldest to newest: ") + chart.samples.join(" · ")
            color: chart.secondary
            wrapMode: Text.WordWrap
        }
    }
}
