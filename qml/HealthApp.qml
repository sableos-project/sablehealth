// SPDX-License-Identifier: Apache-2.0
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sable.Health

Item {
    id: root
    objectName: "healthApp"
    property string appearance: "System"
    property string page: "Dashboard"
    property var draftWidgets: [0, 1, 3, 5]
    property string selectionMessage: ""
    readonly property bool dark: appearance === "Dark" ||
        (appearance === "System" && systemColors.window.r < 0.5)
    readonly property color backgroundColor: dark ? "#000000" : "#F5F7F9"
    readonly property color surfaceColor: dark ? "#141414" : "#FFFFFF"
    readonly property color inkColor: dark ? "#FFFFFF" : "#12171C"
    readonly property color secondaryColor: dark ? "#A6A6A6" : "#515B66"
    readonly property color accentColor: dark ? "#2E9BD6" : "#1A6FA0"
    readonly property var smokeMetric: HealthModel.metric(0, HealthModel.demo)
    readonly property var primaryPages: ["Dashboard", "Sleep", "Move", "Vitals", "Trends"]
    readonly property var detailIds: page === "Sleep" ? [2, 3, 10, 11] :
        page === "Move" ? [0, 6, 7, 8, 9, 14] :
        page === "Vitals" ? [1, 4, 5, 11, 12, 13, 15] : []

    function openPage(name) {
        if (name === "Settings") {
            const saved = HealthModel.dashboardSlots
            draftWidgets = [saved[0], saved[1], saved[2], saved[3]]
            selectionMessage = ""
        }
        page = name
        scroll.contentY = 0
    }

    function selectWidget(slot, id) {
        const next = draftWidgets.slice()
        next[slot] = id
        draftWidgets = next
        selectionMessage = ""
    }

    // Invoked only by the standalone smoke harness, with synthetic data.
    function smokeStep(step) {
        if (step === 0) {
            HealthModel.demo = false
            openPage("Dashboard")
            return smokeMetric.value === "—"
        }
        if (step === 1)
            HealthModel.demo = true
        const pages = ["Dashboard", "Dashboard", "Sleep", "Move", "Vitals", "Trends", "Sources", "Settings"]
        if (step < 1 || step >= pages.length)
            return false
        openPage(pages[step])
        return page === pages[step] && HealthModel.demo
    }

    SystemPalette { id: systemColors }

    Rectangle {
        anchors.fill: parent
        color: root.backgroundColor
    }

    Keys.onEscapePressed: function(event) {
        root.openPage("Dashboard")
        event.accepted = true
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 7

        RowLayout {
            Layout.fillWidth: true
            Label {
                text: qsTr("Sable Health")
                Layout.fillWidth: true
                color: root.inkColor
                font.pixelSize: 21
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            ActionButton {
                text: qsTr("Sources")
                ink: root.inkColor
                surface: root.surfaceColor
                accent: root.accentColor
                selected: root.page === "Sources"
                onClicked: root.openPage("Sources")
            }
            ActionButton {
                text: qsTr("Settings")
                ink: root.inkColor
                surface: root.surfaceColor
                accent: root.accentColor
                selected: root.page === "Settings"
                onClicked: root.openPage("Settings")
            }
        }

        Label {
            Layout.fillWidth: true
            text: HealthModel.demo ? qsTr("Demo · synthetic data only") : qsTr("Not connected · No health records")
            color: root.secondaryColor
            wrapMode: Text.WordWrap
            Accessible.description: text
        }

        Flickable {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: pageBody.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            ColumnLayout {
                id: pageBody
                width: scroll.width
                spacing: 8

                Label {
                    id: heading
                    Layout.fillWidth: true
                    text: root.page
                    font.pixelSize: 19
                    font.bold: true
                    color: root.inkColor
                }

                GridLayout {
                    id: dashboard
                    visible: root.page === "Dashboard"
                    Layout.fillWidth: true
                    columns: width >= 320 && heading.font.pixelSize <= 20 ? 2 : 1
                    columnSpacing: 8
                    rowSpacing: 8
                    Repeater {
                        model: HealthModel.dashboardSlots
                        delegate: MetricCard {
                            required property int index
                            required property var modelData
                            metricId: modelData
                            demo: HealthModel.demo
                            ink: root.inkColor
                            secondary: root.secondaryColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            Layout.fillWidth: true
                            Layout.columnSpan: index >= 2 ? dashboard.columns : 1
                        }
                    }
                }

                GridLayout {
                    visible: root.detailIds.length > 0
                    Layout.fillWidth: true
                    columns: width >= 320 && heading.font.pixelSize <= 20 ? 2 : 1
                    columnSpacing: 8
                    rowSpacing: 8
                    Repeater {
                        model: root.detailIds
                        delegate: MetricCard {
                            required property var modelData
                            metricId: modelData
                            demo: HealthModel.demo
                            ink: root.inkColor
                            secondary: root.secondaryColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            Layout.fillWidth: true
                        }
                    }
                }

                HistoryChart {
                    visible: root.page === "Move" || root.page === "Trends"
                    series: 0
                    demo: HealthModel.demo
                    accent: root.accentColor
                    surface: root.surfaceColor
                    ink: root.inkColor
                    secondary: root.secondaryColor
                    Layout.fillWidth: true
                }

                HistoryChart {
                    visible: root.page === "Vitals" || root.page === "Trends"
                    series: 1
                    demo: HealthModel.demo
                    accent: root.accentColor
                    surface: root.surfaceColor
                    ink: root.inkColor
                    secondary: root.secondaryColor
                    Layout.fillWidth: true
                }

                Rectangle {
                    visible: root.page === "Sources"
                    Layout.fillWidth: true
                    color: root.surfaceColor
                    radius: 12
                    implicitHeight: sourceColumn.implicitHeight + 24
                    ColumnLayout {
                        id: sourceColumn
                        anchors.fill: parent
                        anchors.margins: 12
                        Label {
                            text: qsTr("Google Health")
                            color: root.inkColor
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Not connected. Account authorization and read-only synchronization are planned for SH-N1. No device pairing is needed.")
                            color: root.secondaryColor
                            wrapMode: Text.WordWrap
                        }
                    }
                }

                ColumnLayout {
                    visible: root.page === "Settings"
                    Layout.fillWidth: true
                    spacing: 7
                    Label {
                        text: qsTr("Appearance")
                        color: root.inkColor
                        font.bold: true
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Repeater {
                            model: ["System", "Light", "Dark"]
                            delegate: ActionButton {
                                required property string modelData
                                text: modelData
                                ink: root.inkColor
                                surface: root.surfaceColor
                                accent: root.accentColor
                                selected: root.appearance === modelData
                                Layout.fillWidth: true
                                onClicked: root.appearance = modelData
                            }
                        }
                    }

                    Label {
                        text: qsTr("Data mode")
                        color: root.inkColor
                        font.bold: true
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        ActionButton {
                            text: qsTr("No records")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            selected: !HealthModel.demo
                            Layout.fillWidth: true
                            onClicked: HealthModel.demo = false
                        }
                        ActionButton {
                            text: qsTr("Demo")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            selected: HealthModel.demo
                            Layout.fillWidth: true
                            onClicked: HealthModel.demo = true
                        }
                    }

                    Label {
                        text: qsTr("Customize Dashboard widgets")
                        color: root.inkColor
                        font.bold: true
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                    Repeater {
                        model: 4
                        delegate: ComboBox {
                            id: picker
                            required property int index
                            Layout.fillWidth: true
                            Layout.minimumHeight: 48
                            model: HealthModel.catalog
                            currentIndex: root.draftWidgets[index]
                            Accessible.name: qsTr("Dashboard slot %1").arg(index + 1)
                            onActivated: function(choice) { root.selectWidget(index, choice) }
                        }
                    }
                    Label {
                        visible: root.selectionMessage.length > 0
                        Layout.fillWidth: true
                        text: root.selectionMessage
                        color: root.inkColor
                        wrapMode: Text.WordWrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        ActionButton {
                            text: qsTr("Defaults")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            Layout.fillWidth: true
                            onClicked: {
                                root.draftWidgets = [0, 1, 3, 5]
                                root.selectionMessage = ""
                            }
                        }
                        ActionButton {
                            text: qsTr("Cancel")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            Layout.fillWidth: true
                            onClicked: root.openPage("Dashboard")
                        }
                        ActionButton {
                            text: qsTr("Save")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            selected: true
                            Layout.fillWidth: true
                            onClicked: {
                                if (HealthModel.saveWidgets(root.draftWidgets))
                                    root.openPage("Dashboard")
                                else
                                    root.selectionMessage = qsTr("Choose four different widgets.")
                            }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("US units · Preview preferences reset when the app closes. No health records, account tokens or preferences are saved.")
                        color: root.secondaryColor
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 3
            Repeater {
                model: root.primaryPages
                delegate: ActionButton {
                    required property string modelData
                    text: modelData
                    ink: root.inkColor
                    surface: root.surfaceColor
                    accent: root.accentColor
                    selected: root.page === modelData
                    Layout.minimumWidth: 48
                    Layout.fillWidth: true
                    onClicked: root.openPage(modelData)
                }
            }
        }
    }
}
