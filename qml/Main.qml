import QtQuick 2.6
import "Catalog.js" as Catalog

Rectangle {
    id: root
    color: "#0d1d2b"
    readonly property real u: width / 390
    readonly property var s: manager.state
    readonly property bool detail: !!s.id
    property int tab: 0
    property int scope: 0
    property int order: 0
    property string filter: ""
    property string priorSearch: ""
    readonly property bool grouped: tab !== 0 && !filter
    readonly property var catalog: Catalog.browse(s.catalog || [], tab, filter, scope, order, search.text)
    readonly property var rows: {
        if (!detail) return catalog.rows
        var names = (s.requested || []).slice()
        var grants = s.granted || []
        for (var i = 0; i < grants.length; i++)
            if (names.indexOf(grants[i]) < 0) names.push(grants[i])
        return names
    }
    readonly property string hint: {
        if (s.busy) return "Contacting SailJail…"
        if (s.error) return "State unknown. " + s.error
        if (!detail) {
            var missing = catalog.excluded ? "\nExcluded from grants · " + catalog.excluded : ""
            if (tab === 2 && grouped)
                return catalog.sensitive + " total grants across " + catalog.affected + " apps" + missing
                        + "\nManager review guide for sensitive access."
            return rows.length + (grouped ? " permissions" : " apps") + missing
        }
        if (s.mode === "None") return "Sandbox disabled"
        if (s.mode !== "Normal") return "Read only · " + (s.mode || "Unknown sandbox status")
        if (s.message) return s.message
        if (!s.editable) return "Read only · Launch approval or authorization required"
        if (!(s.requested || []).length) return "No requested permissions"
        return s.dirty ? "Review the highlighted changes before applying." : "Tap a permission to change its grant."
    }
    function drillDown(permission) {
        priorSearch = search.text
        filter = permission
        search.text = ""
    }
    function choose(index) {
        tab = index
        filter = ""
        search.text = ""
        search.focus = false
        scope = 0
        order = index === 0 ? 0 : 1
    }
    Component.onCompleted: manager.refresh()
    Column {
        id: header
        x: 16*u
        width: parent.width - 32*u
        spacing: 9*u
        Item { width: 1; height: 12*u }
        Text {
            textFormat: Text.PlainText
            text: detail ? s.id + "  /  " + (s.mode || "Unknown") : "SAILJAIL MANAGER"
            color: "#77e3cc"
            width: parent.width
            elide: Text.ElideRight
            font.pixelSize: 13*u
            font.letterSpacing: u
        }
        Text {
            textFormat: Text.PlainText
            text: detail ? (s.name || s.id) : filter || ["Applications", "Permissions", "High-risk grants"][tab]
            color: "white"
            width: parent.width
            elide: Text.ElideRight
            font.pixelSize: 27*u
            font.bold: true
        }
        Row {
            visible: !detail
            height: 42*u
            spacing: 5*u
            Repeater {
                model: ["Apps", "Permissions", "High risk"]
                Action {
                    objectName: "tab-" + index
                    width: 116*u
                    label: modelData
                    primary: tab === index
                    onTriggered: root.choose(index)
                }
            }
        }
        Rectangle {
            visible: !detail && !!s.apps
            width: parent.width
            height: 44*u
            color: "#172f40"
            radius: 10*u
            TextInput {
                id: search
                objectName: "search"
                anchors { fill: parent; margins: 10*u; rightMargin: 43*u }
                verticalAlignment: TextInput.AlignVCenter
                font.pixelSize: 16*u
                color: "white"
                clip: true
                onAccepted: focus = false
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !search.text && !search.activeFocus
                    text: grouped ? "Search permissions" : "Search apps or permissions"
                    font: search.font
                    color: "#b8cbd7"
                }
            }
            Text {
                visible: !!search.text
                text: "×"
                font.pixelSize: 24*u
                color: "#77e3cc"
                width: parent.height
                height: width
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                anchors.right: parent.right
                MouseArea { anchors.fill: parent; onClicked: search.text = "" }
            }
        }
        Row {
            visible: !detail
            spacing: 8*u
            height: 41*u
            Action {
                objectName: "scope"
                width: 175*u
                enabled: tab !== 2
                label: tab === 2 ? "Granted only" : ["Requested", "Granted", "Not granted"][scope] + "  ↻"
                onTriggered: scope = (scope + 1) % 3
            }
            Action {
                objectName: "sort"
                width: 175*u
                label: "Sort · " + ["Name", grouped ? "Apps" : "Permissions", "High risk"][order] + "  ↻"
                onTriggered: order = (order + 1) % (tab === 2 ? 2 : 3)
            }
        }
        Text {
            width: parent.width
            text: root.hint
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            color: s.error ? "#ffb594" : "#b8cbd7"
            font.pixelSize: 14*u
        }
    }
    ListView {
        anchors { top: header.bottom; bottom: footer.top; left: parent.left; right: parent.right; margins: 12*u }
        clip: true
        spacing: 5*u
        model: root.rows
        onModelChanged: positionViewAtBeginning()
        delegate: Rectangle {
            id: row
            readonly property var entry: typeof modelData === "string" ? {id:modelData, name:modelData} : modelData
            readonly property string key: entry.id || ""
            readonly property bool appRow: !detail && !grouped
            readonly property string reason: appRow ? "" : Catalog.reason(key)
            objectName: "row-" + key
            width: ListView.view.width
            height: 70*u
            radius: 11*u
            property bool listed: (s.requested || []).indexOf(key) >= 0
            property bool granted: (s.granted || []).indexOf(key) >= 0
            property bool selected: (s.draft || []).indexOf(key) >= 0
            property bool modified: granted !== selected
            color: press.pressed ? "#285365" : modified ? "#244553" : "#172f40"
            border.color: modified ? "#77e3cc" : "transparent"
            Rectangle {
                id: badge
                visible: row.appRow
                anchors { left: parent.left; leftMargin: 12*u; verticalCenter: parent.verticalCenter }
                width: visible ? 44*u : 0
                height: width
                radius: 14*u
                color: icon.status === Image.Ready ? "transparent" : "#295267"
                Text {
                    anchors.centerIn: parent
                    visible: icon.status !== Image.Ready
                    text: (row.entry.name || "?").charAt(0).toUpperCase()
                    color: "#a9f5e6"
                    font.pixelSize: 21*u
                }
                Image {
                    id: icon
                    anchors.fill: parent
                    asynchronous: true
                    fillMode: Image.PreserveAspectFit
                    source: row.appRow ? (row.entry.icon || "") : ""
                }
            }
            Column {
                anchors { left: badge.right; leftMargin: row.appRow ? 12*u : 2*u; right: status.left; rightMargin: 7*u; verticalCenter: parent.verticalCenter }
                spacing: 4*u
                Text {
                    width: parent.width
                    text: row.entry.name || key
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: "white"
                    font.pixelSize: 17*u
                }
                Text {
                    width: parent.width
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 13*u
                    color: row.reason || (row.appRow && row.entry.risk) ? "#ffbd91" : "#b8cbd7"
                    text: {
                        if (row.appRow) {
                            if (row.entry.mode !== "Normal")
                                return row.entry.mode === "None" ? "Sandbox disabled" : (row.entry.mode || "Unknown")
                            return row.entry.granted + " granted · " + row.entry.requested + " requested" +
                                    (row.entry.risk ? " · " + row.entry.risk + " high risk" : "")
                        }
                        if (detail && !row.listed) return "Outside request · Read only"
                        if (row.reason) return row.reason
                        return detail ? "Requested" : row.entry.granted + " granted"
                    }
                }
            }
            Text {
                id: status
                anchors { right: parent.right; rightMargin: 12*u; verticalCenter: parent.verticalCenter }
                text: {
                    if (detail) return modified ? (selected ? "Grant +" : "Revoke −") : selected ? "Granted" : "Denied"
                    if (grouped) return row.entry.count + (row.entry.count === 1 ? " app  ›" : " apps  ›")
                    return filter ? (row.entry.allowed ? "Granted" : "Denied") : "›"
                }
                color: detail && !selected ? "#f4bca7" : "#77e3cc"
                font.pixelSize: (row.appRow && !filter ? 26 : 15)*u
            }
            MouseArea {
                id: press
                anchors.fill: parent
                enabled: !s.busy && (!detail || (!!s.editable && row.listed))
                onClicked: {
                    search.focus = false
                    if (detail) manager.toggle(row.key)
                    else if (grouped) root.drillDown(row.key)
                    else manager.open(row.key)
                }
            }
        }
    }
    Row {
        id: footer
        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 20*u }
        height: 48*u
        spacing: 12*u
        enabled: !s.busy
        Action {
            objectName: "back"
            visible: detail || !!filter
            width: 90*u
            label: s.dirty ? "Discard" : "Back"
            onTriggered: {
                if (!detail) { filter = ""; search.text = priorSearch }
                else if (s.dirty) manager.discard()
                else manager.refresh()
            }
        }
        Action {
            objectName: "undo"
            visible: !!s.undo && !s.dirty
            width: 84*u
            label: "Undo"
            onTriggered: manager.undo()
        }
        Action {
            objectName: "apply"
            width: 164*u
            primary: true
            label: s.dirty ? "Apply changes" : "Refresh"
            onTriggered: s.dirty ? manager.apply() : detail ? manager.open(s.id) : manager.refresh()
        }
    }
}
