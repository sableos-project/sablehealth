// SPDX-License-Identifier: Apache-2.0
pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Sable.Health

Item {
    id: root
    objectName: "healthApp"
    property string appearance: HealthModel.appearance
    property string page: "Dashboard"
    readonly property string pageTitle: googleClient.visible ? qsTr("Connect Google Health") : page
    property var draftWidgets: [0, 1, 3, 5]
    property var draftStyles: [1, 0, 1, 0]
    property string selectionMessage: ""
    readonly property bool dark: appearance === "Dark" ||
        (appearance === "System" && systemColors.window.r < 0.5)
    readonly property color backgroundColor: dark ? "#000000" : "#F5F7F9"
    readonly property color surfaceColor: dark ? "#141414" : "#FFFFFF"
    readonly property color inkColor: dark ? "#FFFFFF" : "#12171C"
    readonly property color secondaryColor: dark ? "#A6A6A6" : "#515B66"
    readonly property color accentColor: dark ? "#2E9BD6" : "#1A6FA0"
    readonly property var smokeMetric: HealthModel.metric(0, HealthModel.demo, HealthModel.sessionActive)
    readonly property var primaryPages: ["Dashboard", "Sleep", "Move", "Vitals", "Trends"]
    readonly property var detailIds: page === "Sleep" ? [2, 3, 10, 11] :
        page === "Move" ? [0, 6, 7, 8, 9, 14] :
        page === "Vitals" ? [1, 4, 5, 11, 12, 13, 15] : []

    function openPage(name) {
        googleClient.visible = false
        if (name === "Settings") {
            const saved = HealthModel.dashboardSlots
            draftWidgets = [saved[0], saved[1], saved[2], saved[3]]
            const styles = HealthModel.dashboardStyles
            draftStyles = [styles[0], styles[1], styles[2], styles[3]]
            selectionMessage = ""
        }
        if (name === "History") HealthModel.openHistory()
        page = name
        scroll.contentY = 0
    }

    function selectWidget(slot, id) {
        const next = draftWidgets.slice()
        next[slot] = id
        draftWidgets = next
        const styles = draftStyles.slice()
        styles[slot] = 0
        draftStyles = styles
        selectionMessage = ""
    }

    function chooseStyle(slot, style) {
        const next = draftStyles.slice(); next[slot] = style; draftStyles = next
        selectionMessage = ""
    }

    function moveWidget(slot, direction) {
        const other = slot + direction
        if (other < 0 || other >= 4) return
        const widgets = draftWidgets.slice(), styles = draftStyles.slice()
        const id = widgets[slot], style = styles[slot]
        widgets[slot] = widgets[other]; styles[slot] = styles[other]
        widgets[other] = id; styles[other] = style
        draftWidgets = widgets; draftStyles = styles; selectionMessage = ""
    }

    function openGoogleClient() {
        googleClient.visible = true
        clientPath.forceActiveFocus(Qt.TabFocusReason)
    }

    function handleBack() {
        if (googleClient.visible) {
            googleClient.visible = false
            return true
        }
        if (historyView.closeDropdown()) return true
        for (let i = 0; i < widgetPickers.count; ++i) {
            const row = widgetPickers.itemAt(i)
            const picker = row ? row.selector : null
            if (picker && picker.popup.visible) {
                picker.popup.close()
                return true
            }
        }
        if (page === "History") { openPage("Trends"); return true }
        if (page === "Help") { page = "Settings"; scroll.contentY = 0; return true }
        if (page === "Dashboard")
            return false
        openPage("Dashboard")
        return true
    }

    function revealFocusedControl(control) {
        if (!control)
            return
        let ancestor = control.parent
        while (ancestor && ancestor !== scroll.contentItem)
            ancestor = ancestor.parent
        if (!ancestor)
            return
        const top = control.mapToItem(scroll.contentItem, 0, 0).y
        const bottom = top + control.height
        if (top < scroll.contentY)
            scroll.contentY = Math.max(0, top)
        else if (bottom > scroll.contentY + scroll.height)
            scroll.contentY = Math.max(0, Math.min(bottom - scroll.height, scroll.contentHeight - scroll.height))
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
        const pages = ["Dashboard", "Dashboard", "Sleep", "Move", "Vitals", "Trends", "Sources", "Settings", "History", "Help"]
        if (step < 1 || step >= pages.length)
            return false
        openPage(pages[step])
        if (step === 6) {
            openGoogleClient()
            return googleClient.visible && clientPath.text.length > 0 && HealthModel.demo
        }
        return page === pages[step] && HealthModel.demo
    }

    SystemPalette { id: systemColors }

    Rectangle {
        anchors.fill: parent
        color: root.backgroundColor
    }

    Shortcut {
        sequences: ["Back", "Alt+Left", "Escape"]
        context: Qt.ApplicationShortcut
        autoRepeat: false
        onActivated: root.handleBack()
    }

    // The viewport supplies width; content supplies height. Do not feed the
    // scroll content's implicit size back into a vertically filling layout.
    Item {
        id: frame
        anchors.fill: parent
        anchors.margins: 8

        Row {
            id: header
            width: frame.width
            spacing: 7
            Label {
                text: qsTr("Sable Health")
                width: Math.max(1, header.width - sourcesButton.width - settingsButton.width - 2 * header.spacing)
                height: Math.max(48, implicitHeight)
                verticalAlignment: Text.AlignVCenter
                color: root.inkColor
                font.pixelSize: 21
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            ActionButton {
                id: sourcesButton
                objectName: "sourcesButton"
                text: qsTr("Sources")
                ink: root.inkColor
                surface: root.surfaceColor
                accent: root.accentColor
                selected: root.page === "Sources"
                onClicked: root.openPage("Sources")
            }
            ActionButton {
                id: settingsButton
                objectName: "settingsButton"
                text: qsTr("Settings")
                ink: root.inkColor
                surface: root.surfaceColor
                accent: root.accentColor
                selected: root.page === "Settings"
                onClicked: root.openPage("Settings")
            }
        }

        Label {
            id: status
            objectName: "connectionStatus"
            anchors.top: header.bottom
            anchors.topMargin: 7
            width: frame.width
            text: HealthModel.demo ? qsTr("Demo · synthetic data only") : HealthModel.sessionStatus
            color: root.secondaryColor
            font.bold: root.page === "Sources"
            wrapMode: Text.WordWrap
            Accessible.description: text
        }

        Flickable {
            id: scroll
            objectName: "pageScroll"
            anchors.top: status.bottom
            anchors.topMargin: 7
            anchors.bottom: navigation.top
            anchors.bottomMargin: 7
            width: frame.width
            contentWidth: width
            contentHeight: pageBody.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            Column {
                id: pageBody
                width: scroll.width
                spacing: 8

                Label {
                    id: heading
                    width: pageBody.width
                    text: root.page
                    font.pixelSize: 19
                    font.bold: true
                    color: root.inkColor
                }

                Flow {
                    id: dashboard
                    visible: root.page === "Dashboard"
                    width: pageBody.width
                    readonly property bool twoColumns: width >= 320 && heading.font.pixelSize <= 20
                    spacing: 8
                    Repeater {
                        model: HealthModel.dashboardSlots
                        delegate: MetricCard {
                            required property int index
                            required property var modelData
                            metricId: modelData
                            showGraph: HealthModel.dashboardStyles[index] === 1
                            demo: HealthModel.demo
                            ink: root.inkColor
                            secondary: root.secondaryColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            width: dashboard.twoColumns && index < 2 ? Math.floor((dashboard.width - dashboard.spacing) / 2) : dashboard.width
                        }
                    }
                }

                ActionButton {
                    objectName: "exploreHistoryButton"
                    visible: root.page === "Trends"
                    text: qsTr("Explore history")
                    ink: root.inkColor; surface: root.surfaceColor; accent: root.accentColor
                    onClicked: root.openPage("History")
                }
                HistoryScreen {
                    id: historyView
                    visible: root.page === "History"
                    width: pageBody.width
                    ink: root.inkColor; secondary: root.secondaryColor
                    surface: root.surfaceColor; accent: root.accentColor
                }
                Label {
                    objectName: "helpText"
                    visible: root.page === "Help"
                    width: pageBody.width
                    text: qsTr("Connect Google Health in Sources, then use Sync now. History is in Trends → Explore history.\n\nUse Tab or arrow navigation to move focus, and Enter/Space to activate a control. Back closes a dropdown first, then returns to the previous screen.\n\nTheme and dashboard choices are saved on this phone. Demo is synthetic. Your Google session and health records clear when the app closes; connect again next time.\n\nMissing readings stay missing. Google-reported platform names do not independently identify a wearable. Sable Health is a wellness viewer, not medical advice.")
                    wrapMode: Text.Wrap
                    color: root.inkColor
                }
                Flow {
                    id: details
                    objectName: "detailCards"
                    visible: root.detailIds.length > 0
                    width: pageBody.width
                    readonly property bool twoColumns: width >= 320 && heading.font.pixelSize <= 20
                    spacing: 8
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
                            width: details.twoColumns ? Math.floor((details.width - details.spacing) / 2) : details.width
                        }
                    }
                }

                HistoryChart {
                    objectName: "stepsHistory"
                    visible: root.page === "Move" || root.page === "Trends"
                    series: 0
                    demo: HealthModel.demo
                    accent: root.accentColor
                    surface: root.surfaceColor
                    ink: root.inkColor
                    secondary: root.secondaryColor
                    width: pageBody.width
                }

                HistoryChart {
                    objectName: "restingHistory"
                    visible: root.page === "Vitals" || root.page === "Trends"
                    series: 1
                    demo: HealthModel.demo
                    accent: root.accentColor
                    surface: root.surfaceColor
                    ink: root.inkColor
                    secondary: root.secondaryColor
                    width: pageBody.width
                }

                Rectangle {
                    visible: root.page === "Sources"
                    width: pageBody.width
                    color: root.surfaceColor
                    radius: 12
                    implicitHeight: sourceColumn.implicitHeight + 24
                    Column {
                        id: sourceColumn
                        x: 12
                        y: 12
                        width: Math.max(0, parent.width - 24)
                        spacing: 6
                        Label {
                            text: qsTr("Google Health")
                            color: root.inkColor
                            font.bold: true
                        }
                        Label {
                            width: sourceColumn.width
                            text: qsTr("Read-only Google Health session. Combined summaries for the selected day. Individual record origins appear below when Google provides them. Refreshes while open; no device pairing.")
                            color: root.secondaryColor
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            width: sourceColumn.width
                            text: qsTr("Reads activity, heart metrics and sleep. Google controls consent. Your session is kept only until you close the app.")
                            color: root.secondaryColor
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            width: parent.width
                            text: qsTr("Record date: ") + HealthModel.recordDate + qsTr(" · Sleep uses its wake date. Today's activity is still in progress.")
                            color: root.secondaryColor
                            wrapMode: Text.WordWrap
                        }
                        Row {
                            width: parent.width
                            spacing: 6
                            Repeater {
                                model: [qsTr("Today"), qsTr("Yesterday")]
                                ActionButton {
                                    required property string modelData
                                    required property int index
                                    objectName: "recordDay" + index
                                    width: Math.max(48, (sourceColumn.width - 6) / 2)
                                    text: modelData
                                    selected: HealthModel.recordDayOffset === index
                                    ink: root.inkColor
                                    surface: root.surfaceColor
                                    accent: root.accentColor
                                    onClicked: HealthModel.recordDayOffset = index
                                }
                            }
                        }
                        ActionButton {
                            id: connectGoogleButton
                            objectName: "connectGoogleButton"
                            visible: !HealthModel.connected && !googleClient.visible
                            text: HealthModel.busy ? qsTr("Connecting…") : qsTr("Connect Google Health")
                            enabled: !HealthModel.busy
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            onClicked: root.openGoogleClient()
                        }
                        Column {
                            id: googleClient
                            objectName: "googleClientPanel"
                            visible: false
                            width: sourceColumn.width
                            spacing: 6
                            Label {
                                text: qsTr("Google Desktop client file")
                                color: root.inkColor
                            }
                            TextField {
                                id: clientPath
                                objectName: "googleClientPath"
                                width: parent.width
                                implicitHeight: 48
                                text: HealthModel.defaultGoogleClientPath
                                maximumLength: 4096
                                selectByMouse: true
                                Accessible.name: qsTr("Google Desktop client file path")
                            }
                            Label {
                                width: parent.width
                                text: qsTr("Use the saved client file or enter its full path. Continue opens Google sign-in in your browser.")
                                color: root.secondaryColor
                                wrapMode: Text.WordWrap
                            }
                            Row {
                                width: parent.width
                                spacing: 6
                                ActionButton {
                                    objectName: "continueGoogleButton"
                                    width: Math.max(48, (parent.width - parent.spacing) / 2)
                                    text: qsTr("Continue to Google")
                                    enabled: clientPath.text.length > 0 && !HealthModel.busy
                                    ink: root.inkColor
                                    surface: root.surfaceColor
                                    accent: root.accentColor
                                    onClicked: {
                                        googleClient.visible = false
                                        HealthModel.connectGooglePath(clientPath.text)
                                    }
                                }
                                ActionButton {
                                    objectName: "cancelGoogleButton"
                                    width: Math.max(48, (parent.width - parent.spacing) / 2)
                                    text: qsTr("Cancel")
                                    ink: root.inkColor
                                    surface: root.surfaceColor
                                    accent: root.accentColor
                                    onClicked: {
                                        googleClient.visible = false
                                        connectGoogleButton.forceActiveFocus(Qt.TabFocusReason)
                                    }
                                }
                            }
                        }
                        ActionButton {
                            visible: HealthModel.connected
                            objectName: "syncNowButton"
                            text: HealthModel.busy ? qsTr("Syncing…") : qsTr("Sync now")
                            enabled: !HealthModel.busy
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            onClicked: HealthModel.refresh()
                        }
                        ActionButton {
                            visible: HealthModel.connected || HealthModel.sessionActive || HealthModel.busy
                            text: qsTr("Disconnect")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            onClicked: HealthModel.clearSession()
                        }
                        Label {
                            visible: HealthModel.sessionActive && !HealthModel.demo
                            text: qsTr("Google-reported record origins")
                            width: parent.width
                            wrapMode: Text.WordWrap
                            font.bold: true
                            color: root.inkColor
                        }
                        Label {
                            objectName: "sourceNote"
                            visible: HealthModel.sessionActive && !HealthModel.demo
                            text: HealthModel.sourceNote
                            textFormat: Text.PlainText
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: root.secondaryColor
                        }
                        Repeater {
                            model: HealthModel.demo ? [] : HealthModel.sourceOrigins
                            delegate: OriginCard {
                                required property var modelData
                                required property int index
                                objectName: "originGroup" + index
                                width: sourceColumn.width
                                title: modelData.label
                                detail: modelData.detail
                                note: qsTr("%1 records").arg(modelData.records)
                                ink: root.inkColor
                                secondary: root.secondaryColor
                                surface: root.backgroundColor
                            }
                        }
                        Label {
                            visible: HealthModel.sessionActive && !HealthModel.demo
                            text: qsTr("Names are reported by Google. Record counts are not device counts. Combined summaries may not identify a device.")
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: root.secondaryColor
                        }
                    }
                }

                Column {
                    id: sleepOrigins
                    visible: root.page === "Sleep" && HealthModel.sessionActive && !HealthModel.demo
                    width: pageBody.width
                    spacing: 7
                    Label {
                        text: qsTr("Sleep records by origin")
                        width: parent.width
                        wrapMode: Text.WordWrap
                        color: root.inkColor
                        font.bold: true
                    }
                    Label {
                        objectName: "sleepOriginNote"
                        text: HealthModel.sourceSleepNote
                        width: parent.width
                        wrapMode: Text.WordWrap
                        color: root.secondaryColor
                    }
                    Repeater {
                        model: HealthModel.demo ? [] : HealthModel.sourceSleepRecords
                        delegate: OriginCard {
                            required property var modelData
                            required property int index
                            objectName: "sleepOrigin" + index
                            width: sleepOrigins.width
                            title: modelData.origin
                            detail: modelData.duration + " · " + modelData.schedule
                            note: modelData.selected ? qsTr("Primary shown above") : qsTr("Individual record")
                            ink: root.inkColor
                            secondary: root.secondaryColor
                            surface: root.surfaceColor
                        }
                    }
                }

                Column {
                    visible: root.page === "Move"
                    width: pageBody.width
                    spacing: 7
                    Label {
                        width: parent.width
                        text: qsTr("Illustrative heart-rate bands")
                        color: root.inkColor
                        font.bold: true
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        width: parent.width
                        text: qsTr("Enter your own maximum and optional resting rate. These bands explain a calculation; they are not a personalized exercise prescription.")
                        color: root.secondaryColor
                        wrapMode: Text.WordWrap
                    }
                    SpinBox {
                        id: maximumRate
                        objectName: "maximumRate"
                        from: 0
                        to: 300
                        value: 0
                        editable: true
                        height: Math.max(48, implicitHeight)
                        Accessible.name: qsTr("Maximum heart rate; zero means not supplied")
                    }
                    SpinBox {
                        id: restingRate
                        objectName: "restingRate"
                        from: 0
                        to: 299
                        value: 0
                        editable: true
                        height: Math.max(48, implicitHeight)
                        Accessible.name: qsTr("Resting heart rate; zero uses percent maximum")
                    }
                    Repeater {
                        model: HealthModel.heartRateZones(maximumRate.value, restingRate.value)
                        delegate: Label {
                            required property var modelData
                            width: pageBody.width
                            color: root.inkColor
                            text: modelData.lower.toFixed(1) + " – " + modelData.upper.toFixed(1) + " bpm"
                        }
                    }
                }

                Column {
                    id: settings
                    visible: root.page === "Settings"
                    width: pageBody.width
                    spacing: 7
                    Label {
                        text: qsTr("Appearance")
                        color: root.inkColor
                        font.bold: true
                    }
                    Row {
                        id: appearanceRow
                        width: settings.width
                        spacing: 5
                        Repeater {
                            model: ["System", "Light", "Dark"]
                            delegate: ActionButton {
                                required property string modelData
                                text: modelData
                                ink: root.inkColor
                                surface: root.surfaceColor
                                accent: root.accentColor
                                selected: root.appearance === modelData
                                width: Math.floor((appearanceRow.width - 2 * appearanceRow.spacing) / 3)
                                onClicked: HealthModel.appearance = modelData
                            }
                        }
                    }

                    Label {
                        text: qsTr("Data mode")
                        color: root.inkColor
                        font.bold: true
                    }
                    Row {
                        id: dataRow
                        width: settings.width
                        spacing: 5
                        ActionButton {
                            text: HealthModel.sessionActive ? qsTr("Google Health") : qsTr("No records")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            selected: !HealthModel.demo
                            width: Math.floor((dataRow.width - dataRow.spacing) / 2)
                            onClicked: HealthModel.demo = false
                        }
                        ActionButton {
                            text: qsTr("Demo")
                            objectName: "demoButton"
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            selected: HealthModel.demo
                            width: Math.floor((dataRow.width - dataRow.spacing) / 2)
                            onClicked: HealthModel.demo = true
                        }
                    }

                    Label {
                        text: qsTr("Customize Dashboard widgets")
                        color: root.inkColor
                        font.bold: true
                        width: settings.width
                        wrapMode: Text.WordWrap
                    }
                    Repeater {
                        id: widgetPickers
                        model: 4
                        delegate: Column {
                            id: slot
                            required property int index
                            property alias selector: picker
                            width: settings.width
                            spacing: 5
                            Row {
                                id: choice
                                width: slot.width
                                spacing: 4
                                ComboBox {
                                    id: picker
                                    objectName: "dashboardPicker" + slot.index
                                    width: Math.max(48, choice.width - 104)
                                    height: Math.max(48, implicitHeight)
                                    model: HealthModel.catalog
                                    currentIndex: root.draftWidgets[slot.index]
                                    Accessible.name: qsTr("Dashboard slot %1").arg(slot.index + 1)
                                    onActivated: function(id) { root.selectWidget(slot.index, id) }
                                }
                                ActionButton {
                                    objectName: "moveWidgetUp" + slot.index
                                    text: "↑"; width: 48
                                    enabled: slot.index > 0
                                    Accessible.name: qsTr("Move slot %1 up").arg(slot.index + 1)
                                    ink: root.inkColor; surface: root.surfaceColor; accent: root.accentColor
                                    onClicked: root.moveWidget(slot.index, -1)
                                }
                                ActionButton {
                                    objectName: "moveWidgetDown" + slot.index
                                    text: "↓"; width: 48
                                    enabled: slot.index < 3
                                    Accessible.name: qsTr("Move slot %1 down").arg(slot.index + 1)
                                    ink: root.inkColor; surface: root.surfaceColor; accent: root.accentColor
                                    onClicked: root.moveWidget(slot.index, 1)
                                }
                            }
                            Label {
                                width: slot.width
                                text: HealthModel.catalog[root.draftWidgets[slot.index]] + " · " + HealthModel.widgetAvailability(root.draftWidgets[slot.index])
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                color: root.secondaryColor
                            }
                            Row {
                                visible: HealthModel.visualSupported(root.draftWidgets[slot.index])
                                spacing: 5
                                ActionButton {
                                    objectName: "widgetText" + slot.index
                                    text: qsTr("Text")
                                    selected: root.draftStyles[slot.index] === 0
                                    ink: root.inkColor; surface: root.surfaceColor; accent: root.accentColor
                                    onClicked: root.chooseStyle(slot.index, 0)
                                }
                                ActionButton {
                                    objectName: "widgetVisual" + slot.index
                                    text: qsTr("Visual")
                                    selected: root.draftStyles[slot.index] === 1
                                    ink: root.inkColor; surface: root.surfaceColor; accent: root.accentColor
                                    onClicked: root.chooseStyle(slot.index, 1)
                                }
                            }
                        }
                    }
                    Label {
                        visible: root.selectionMessage.length > 0
                        width: settings.width
                        text: root.selectionMessage
                        color: root.inkColor
                        wrapMode: Text.WordWrap
                    }
                    Row {
                        id: saveRow
                        width: settings.width
                        spacing: 5
                        ActionButton {
                            text: qsTr("Defaults")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            width: Math.floor((saveRow.width - 2 * saveRow.spacing) / 3)
                            onClicked: {
                                root.draftWidgets = [0, 1, 3, 5]
                                root.draftStyles = [1, 0, 1, 0]
                                root.selectionMessage = ""
                            }
                        }
                        ActionButton {
                            text: qsTr("Cancel")
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            width: Math.floor((saveRow.width - 2 * saveRow.spacing) / 3)
                            onClicked: root.openPage("Dashboard")
                        }
                        ActionButton {
                            text: qsTr("Save")
                            objectName: "saveButton"
                            ink: root.inkColor
                            surface: root.surfaceColor
                            accent: root.accentColor
                            selected: true
                            width: Math.floor((saveRow.width - 2 * saveRow.spacing) / 3)
                            onClicked: {
                                if (HealthModel.saveLayout(root.draftWidgets, root.draftStyles))
                                    root.openPage("Dashboard")
                                else
                                    root.selectionMessage = HealthModel.preferencesStatus
                            }
                        }
                    }
                    Label {
                        width: settings.width
                        text: HealthModel.preferencesStatus.length ? HealthModel.preferencesStatus : qsTr("US units · Theme and dashboard choices are saved on this phone. Your Google session and health records clear when the app closes. Steps progress needs a verified goal; the progress example is Demo only.")
                        color: root.secondaryColor
                        wrapMode: Text.WordWrap
                    }
                    ActionButton {
                        objectName: "helpButton"
                        text: qsTr("Help")
                        ink: root.inkColor; surface: root.surfaceColor; accent: root.accentColor
                        onClicked: root.openPage("Help")
                    }
                }
            }
        }

        Flickable {
            id: navigation
            anchors.bottom: parent.bottom
            width: frame.width
            height: 48
            contentWidth: navRow.width
            contentHeight: height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Row {
                id: navRow
                width: Math.max(navigation.width, 5 * 48 + 4 * spacing)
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
                        width: (navRow.width - 4 * navRow.spacing) / 5
                        onClicked: root.openPage(modelData)
                    }
                }
            }
        }
    }
}
