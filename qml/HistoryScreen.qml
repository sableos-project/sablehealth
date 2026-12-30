// SPDX-License-Identifier: Apache-2.0
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Sable.Health

Column {
    id: screen
    objectName: "historyScreen"
    required property color ink
    required property color secondary
    required property color surface
    required property color accent
    function closeDropdown() {
        if (!metricPicker.popup.visible) return false
        metricPicker.popup.close()
        return true
    }
    property bool graphMode: true
    spacing: 8
    ComboBox {
        id: metricPicker
        objectName: "historyMetricPicker"
        width: screen.width
        height: Math.max(48, implicitHeight)
        model: HealthModel.rangeMetrics
        textRole: "name"
        valueRole: "id"
        currentIndex: HealthModel.rangeMetricIndex
        Accessible.name: qsTr("History metric")
        onActivated: HealthModel.rangeMetric = currentValue
    }
    Label {
        width: screen.width
        text: HealthModel.rangeTitle
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        color: screen.ink
        font.bold: true
    }
    Row {
        id: periods
        width: screen.width
        spacing: 5
        Repeater {
            model: [7, 30, 90]
            delegate: ActionButton {
                required property int modelData
                objectName: "historyDays" + modelData
                text: qsTr("%1 days").arg(modelData)
                width: Math.floor((periods.width - 2 * periods.spacing) / 3)
                selected: HealthModel.rangeDays === modelData
                ink: screen.ink; surface: screen.surface; accent: screen.accent
                onClicked: HealthModel.rangeDays = modelData
            }
        }
    }
    Label {
        width: screen.width
        text: qsTr("Window ends %1").arg(HealthModel.recordDate)
        wrapMode: Text.Wrap
        color: screen.secondary
    }
    Row {
        id: dates
        width: screen.width
        spacing: 5
        ActionButton {
            objectName: "historyPreviousDay"
            text: qsTr("Previous day")
            width: Math.floor((dates.width - 2 * dates.spacing) / 3)
            enabled: HealthModel.recordDayOffset < 365
            ink: screen.ink; surface: screen.surface; accent: screen.accent
            onClicked: HealthModel.recordDayOffset += 1
        }
        ActionButton {
            objectName: "historyToday"
            text: qsTr("Today")
            width: Math.floor((dates.width - 2 * dates.spacing) / 3)
            ink: screen.ink; surface: screen.surface; accent: screen.accent
            onClicked: HealthModel.recordDayOffset = 0
        }
        ActionButton {
            objectName: "historyNextDay"
            text: qsTr("Next day")
            width: Math.floor((dates.width - 2 * dates.spacing) / 3)
            enabled: HealthModel.recordDayOffset > 0
            ink: screen.ink; surface: screen.surface; accent: screen.accent
            onClicked: HealthModel.recordDayOffset -= 1
        }
    }
    Label {
        objectName: "historyReadStatus"
        width: screen.width
        text: HealthModel.rangeStatus
        wrapMode: Text.Wrap
        color: screen.secondary
    }
    Row {
        id: displayMode
        width: screen.width
        spacing: 6
        ActionButton {
            objectName: "historyGraphMode"
            text: qsTr("Graph")
            width: (displayMode.width - displayMode.spacing) / 2
            selected: screen.graphMode
            ink: screen.ink; surface: screen.surface; accent: screen.accent
            onClicked: screen.graphMode = true
        }
        ActionButton {
            objectName: "historyTextMode"
            text: qsTr("Text")
            width: (displayMode.width - displayMode.spacing) / 2
            selected: !screen.graphMode
            ink: screen.ink; surface: screen.surface; accent: screen.accent
            onClicked: screen.graphMode = false
        }
    }
    RangeChart {
        visible: screen.graphMode
        width: screen.width
        rows: screen.visible && screen.graphMode ? HealthModel.rangeRows : []
        plotType: HealthModel.rangePlot
        unit: HealthModel.rangeUnit
        ink: screen.ink; secondary: screen.secondary; surface: screen.surface; accent: screen.accent
    }
    Column {
        id: textRows
        objectName: "historyTextRows"
        visible: !screen.graphMode
        width: screen.width
        spacing: 6
        Repeater {
            model: textRows.visible ? HealthModel.rangeRows : []
            delegate: Column {
                id: entry
                required property var modelData
                width: textRows.width
                Label {
                    width: entry.width
                    text: entry.modelData.date + " · " + entry.modelData.value
                    color: screen.ink; textFormat: Text.PlainText; wrapMode: Text.Wrap
                    font.bold: true
                }
                Label {
                    width: entry.width
                    text: entry.modelData.detail
                    color: screen.secondary; textFormat: Text.PlainText; wrapMode: Text.Wrap
                }
            }
        }
    }
    Label {
        width: screen.width
        text: qsTr("Daily Google Health records; source devices may be combined. Sleep uses its wake date. SpO₂ uses its provider UTC date. Today's activity is in progress.")
        wrapMode: Text.Wrap
        color: screen.secondary
    }
}
