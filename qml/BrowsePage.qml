import QtQuick 2.6
import Sailfish.Silica 1.0
import "Catalog.js" as Catalog

Page {
    id: page
    objectName: status === PageStatus.Active ? "main" : ""
    property int tab: 0
    property int scope: 0
    property int order: 0
    property string filter: ""
    property string query: ""
    readonly property bool grouped: tab !== 0 && !filter
    readonly property var stateData: manager.state
    readonly property var catalog: Catalog.browse(stateData.catalog || [], tab, filter, scope, order, query)
    readonly property int margin: Theme.horizontalPageMargin
    readonly property color warning: palette.colorScheme === Theme.LightOnDark ? "#ffc18f" : "#8a3700"

    onStatusChanged: {
        if (status === PageStatus.Active && (stateData.id || !stateData.apps) && !stateData.busy)
            manager.refresh()
    }
    function goBack() { pageStack.pop() }
    function choose(index) {
        tab = index
        list.headerItem.reset(index)
        jumpToTop.restart()
    }

    Timer {
        id: jumpToTop
        interval: 80
        onTriggered: list.positionViewAtBeginning()
    }
    SilicaListView {
        id: list
        anchors.fill: parent
        model: page.catalog.rows
        PullDownMenu {
            MenuItem { text: "Activity history"; onClicked: pageStack.push(Qt.resolvedUrl("ActivityPage.qml")) }
            MenuItem {
                text: "Refresh"
                enabled: !page.stateData.busy
                onClicked: manager.refresh()
            }
        }
        header: Column {
            function reset(index) {
                search.text = ""
                search.focus = false
                grantMenu.currentIndex = 0
                sortMenu.currentIndex = index === 0 ? 0 : 1
            }
            Component.onCompleted: {
                grantMenu.currentIndex = page.scope
                sortMenu.currentIndex = page.order
            }
            width: list.width
            PageHeader {
                id: heading
                IconButton {
                    parent: heading.extraContent
                    objectName: "history"
                    anchors.verticalCenter: parent.verticalCenter
                    icon.source: "image://theme/icon-m-diagnostic"
                    onClicked: pageStack.push(Qt.resolvedUrl("ActivityPage.qml"))
                }
                title: page.filter || "SailJail Manager"
                description: page.filter ? Catalog.reason(page.filter) : ""
            }
            Row {
                visible: !page.filter
                x: page.margin
                width: parent.width - 2*x
                spacing: Theme.paddingSmall
                Repeater {
                    model: ["Apps", "Permissions", "High risk"]
                    BackgroundItem {
                        objectName: "tab-" + index
                        width: (parent.width - 2*parent.spacing) / 3
                        height: Theme.itemSizeExtraSmall
                        onClicked: page.choose(index)
                        Rectangle {
                            anchors.fill: parent
                            radius: height/2
                            color: index === page.tab ? Theme.rgba(page.palette.highlightColor, 0.22) : "transparent"
                            border.color: Theme.rgba(page.palette.primaryColor, 0.2)
                            border.width: index === page.tab ? 0 : 1
                        }
                        Label {
                            anchors.centerIn: parent
                            text: modelData
                            font.pixelSize: Theme.fontSizeSmall
                            font.bold: index === page.tab
                            color: index === page.tab ? page.palette.highlightColor : page.palette.primaryColor
                        }
                    }
                }
            }
            SearchField {
                id: search
                objectName: "search"
                width: parent.width
                placeholderText: page.grouped ? "Search permissions" : "Search apps or permissions"
                text: page.query
                onTextChanged: page.query = text
                EnterKey.onClicked: focus = false
            }
            Row {
                x: page.margin
                width: parent.width - 2*x
                spacing: Theme.paddingMedium
                MiniComboBox {
                    id: grantMenu
                    objectName: "scope"
                    visible: page.tab !== 2
                    width: parent.width * 0.43
                    onCurrentIndexChanged: if (currentIndex >= 0) page.scope = currentIndex
                    menu: ContextMenu {
                        MenuItem { objectName: "scope-0"; text: "Requested" }
                        MenuItem { objectName: "scope-1"; text: "Granted" }
                        MenuItem { objectName: "scope-2"; text: "Not granted" }
                    }
                }
                MiniComboBox {
                    id: sortMenu
                    objectName: "sort"
                    width: parent.width * 0.52
                    onCurrentIndexChanged: if (currentIndex >= 0) page.order = currentIndex
                    menu: ContextMenu {
                        MenuItem { objectName: "sort-0"; text: "Sort by name" }
                        MenuItem { objectName: "sort-1"; text: page.grouped ? "Most apps" : "Most permissions" }
                        MenuItem { objectName: "sort-2"; text: "High risk first"; visible: page.tab !== 2 }
                    }
                }
            }
            SectionHeader {
                text: page.tab === 2 && page.grouped
                    ? page.catalog.sensitive + " grants · " + page.catalog.affected + " apps"
                    : list.count + (page.grouped ? (list.count === 1 ? " permission" : " permissions")
                                                 : (list.count === 1 ? " app" : " apps"))
            }
            Label {
                visible: page.tab === 2 && page.grouped
                x: page.margin
                width: parent.width - 2*x
                color: page.palette.secondaryColor
                font.pixelSize: Theme.fontSizeSmall
                wrapMode: Text.Wrap
                text: "Direct grants only. Profiles may overlap." +
                      (page.catalog.excluded ? "\nExcluded · " + page.catalog.excluded : "")
            }
            Item { width: 1; height: Theme.paddingSmall }
        }
        delegate: BackgroundItem {
            id: row
            objectName: "row-" + entry.id
            readonly property var entry: modelData
            readonly property bool app: !page.grouped
            width: list.width
            height: Math.max(Theme.itemSizeMedium, labels.height + Theme.paddingLarge)
            enabled: !page.stateData.busy
            onClicked: {
                page.forceActiveFocus()
                if (page.grouped) {
                    pageStack.push(Qt.resolvedUrl("BrowsePage.qml"), {
                        filter: entry.id, tab: page.tab, scope: page.scope, order: 0
                    })
                } else {
                    manager.open(entry.id)
                    pageStack.push(Qt.resolvedUrl("EditPage.qml"), { appId: entry.id, appName: entry.name })
                }
            }
            Item {
                id: badge
                x: page.margin
                width: row.app ? Theme.iconSizeLauncher : 0
                height: width
                anchors.verticalCenter: parent.verticalCenter
                visible: row.app
                Label {
                    visible: icon.status !== Image.Ready
                    anchors.centerIn: parent
                    text: row.entry.name.charAt(0).toUpperCase()
                    color: page.palette.highlightColor
                }
                Image {
                    id: icon
                    objectName: "appIcon"
                    anchors.fill: parent
                    asynchronous: true
                    fillMode: Image.PreserveAspectFit
                    source: row.entry.icon || ""
                }
            }
            Column {
                id: labels
                anchors {
                    left: badge.right; leftMargin: row.app ? Theme.paddingMedium : 0
                    right: count.left; rightMargin: Theme.paddingSmall
                    verticalCenter: parent.verticalCenter
                }
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    text: row.entry.name
                    color: row.highlighted ? page.palette.highlightColor : page.palette.primaryColor
                    truncationMode: TruncationMode.Fade
                }
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    font.pixelSize: Theme.fontSizeExtraSmall
                    truncationMode: TruncationMode.Fade
                    color: page.palette.secondaryColor
                    text: {
                        if (!row.app) return row.entry.risk || row.entry.granted + " granted"
                        if (page.filter) return row.entry.id
                        if (row.entry.mode === "None") return "Sandbox disabled"
                        if (row.entry.mode !== "Normal") return row.entry.mode || "Unknown"
                        return row.entry.granted + " granted · " + row.entry.requested + " requested"
                    }
                }
            }
            Label {
                id: count
                anchors { right: parent.right; rightMargin: page.margin; verticalCenter: parent.verticalCenter }
                font.pixelSize: Theme.fontSizeSmall
                text: {
                    if (!row.app) return row.entry.count + (row.entry.count === 1 ? " app" : " apps")
                    if (page.filter) return row.entry.allowed ? "Granted" : "Not granted"
                    return row.entry.risk ? row.entry.risk + " high risk" : ""
                }
                color: row.app && !page.filter ? page.warning : page.palette.highlightColor
            }
            Rectangle {
                visible: page.tab === 2 && page.grouped
                x: page.margin
                width: visible ? (parent.width - 2*x)*row.entry.count/Math.max(1,page.catalog.affected) : 0
                anchors.bottom: parent.bottom
                height: Theme.paddingSmall / 3
                color: page.warning
            }
        }
        ViewPlaceholder {
            enabled: !page.stateData.busy && !list.count
            text: page.stateData.error || "No matches"
            hintText: page.stateData.error ? "Pull down to refresh" : "Try another search or filter"
        }
        VerticalScrollDecorator {}
    }
    PageBusyIndicator { running: !!page.stateData.busy }
}
