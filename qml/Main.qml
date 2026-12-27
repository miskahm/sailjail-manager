import QtQuick 2.6
import "Catalog.js" as Catalog

Rectangle {
    id: root
    objectName: "main"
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
            if (!rows.length) return "No matches · Try another search or filter"
            if (tab === 2 && grouped)
                return catalog.sensitive + " sensitive grants across " + catalog.affected + " apps"
            return rows.length + (grouped ? (rows.length === 1 ? " permission" : " permissions") :
                   (rows.length === 1 ? " app" : " apps"))
        }
        if (s.mode === "None") return "Sandbox disabled"
        if (s.mode === "Compatibility") return "Read only · Default sandbox profile"
        if (s.mode !== "Normal") return "Read only · " + (s.mode || "Unknown sandbox status")
        if (s.message) return s.message
        if (!(s.requested || []).length) return "No requested permissions"
        if (s.launchState === 0) return "Read only · Launch not yet approved"
        if (s.launchState === 2) return "Read only · Launch blocked"
        if (!s.editable) return "Read only · Permission changes unavailable"
        return s.dirty ? "Review the highlighted changes before applying." : "Tap a permission to change its grant."
    }
    function drillDown(permission) {
        priorSearch = search.text
        filter = permission
        search.text = ""
    }
    function choose(index) {
        closeMenus()
        tab = index
        filter = ""
        search.text = ""
        search.focus = false
        scope = 0
        order = index === 0 ? 0 : 1
    }
    Component.onCompleted: manager.refresh()
    function pickOption(index) {
        menu.picker.selected(index)
        closeMenus()
    }
    function closeMenus() {
        scopePicker.expanded = false
        sortPicker.expanded = false
    }
    Column {
        id: header
        z: 2
        x: 16*u
        width: parent.width - 32*u
        spacing: 8*u
        Item { width: 1; height: 8*u }
        Item {
            width: parent.width
            height: 46*u
            Text {
                anchors { left: parent.left; right: refresh.left; verticalCenter: parent.verticalCenter }
                textFormat: Text.PlainText
                text: detail ? (s.name || s.id) : filter || "SailJail Manager"
                color: "white"
                elide: Text.ElideRight
                font.pixelSize: 26*u
                font.bold: true
            }
            Text {
                id: refresh
                objectName: "refresh"
                anchors.right: parent.right
                width: visible ? 78*u : 0
                height: parent.height
                visible: !detail
                text: "Refresh"
                color: "#77e3cc"
                font.pixelSize: 17*u
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                MouseArea { anchors.fill: parent; enabled: !s.busy; onClicked: manager.refresh() }
            }
        }
        Text {
            visible: detail
            width: parent.width
            textFormat: Text.PlainText
            text: (s.id || "") + "  /  " + (s.mode || "Unknown")
            color: "#77e3cc"
            font.pixelSize: 15*u
            elide: Text.ElideMiddle
        }
        Row {
            visible: !detail && !filter
            height: 42*u
            Repeater {
                model: ["Apps", "Permissions", "High risk"]
                Item {
                    objectName: "tab-" + index
                    width: header.width / 3
                    height: parent.height
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        color: tab === index ? "#77e3cc" : "#c6d6df"
                        font.pixelSize: 17*u
                        font.bold: tab === index
                    }
                    Rectangle {
                        anchors.bottom: parent.bottom
                        width: parent.width
                        height: (tab === index ? 3 : 1)*u
                        color: tab === index ? "#77e3cc" : "#345268"
                    }
                    MouseArea { anchors.fill: parent; onClicked: root.choose(index) }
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
            id: pickerRow
            width: parent.width
            height: 42*u
            spacing: 8*u
            Picker {
                id: scopePicker
                objectName: "scope"
                visible: tab !== 2
                width: 158*u
                unit: u
                prefix: ""
                options: ["Requested", "Granted", "Not granted"]
                current: scope
                onSelected: scope = choice
                onExpandedChanged: if (expanded) sortPicker.expanded = false
            }
            Picker {
                id: sortPicker
                objectName: "sort"
                width: 192*u
                unit: u
                prefix: "Sort · "
                options: tab === 2 ? ["Name", "App count"] : ["Name", grouped ? "App count" : "Permissions", "High risk"]
                current: order
                onSelected: root.order = choice
                onExpandedChanged: if (expanded) scopePicker.expanded = false
            }
            Text {
                visible: tab === 2
                width: 158*u
                height: parent.height
                horizontalAlignment: Text.AlignRight
                verticalAlignment: Text.AlignVCenter
                text: "Granted only"
                font.pixelSize: 15*u
                color: "#ffbf98"
            }
        }
        Text {
            width: parent.width
            text: root.hint
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            color: s.error ? "#ffb594" : tab === 2 && grouped && !detail ? "#ffbf98" : "#c9dce6"
            font.pixelSize: (detail || tab === 2 ? 17 : 15)*u
        }
        Text {
            visible: !detail && grouped && tab === 2
            width: parent.width
            text: "Direct grants only. Profiles may overlap." + (catalog.excluded ? "\nExcluded · " + catalog.excluded : "")
            wrapMode: Text.Wrap
            color: "#b8cbd7"
            font.pixelSize: 14*u
        }
    }
    Item {
        id: menu
        anchors.fill: parent
        z: 3
        visible: scopePicker.expanded || sortPicker.expanded
        property var picker: scopePicker.expanded ? scopePicker : sortPicker
        MouseArea { anchors.fill: parent; onClicked: root.closeMenus() }
        Column {
            x: header.x + menu.picker.x
            y: header.y + pickerRow.y + pickerRow.height + 4*u
            width: menu.picker.width
            Repeater {
                model: menu.visible ? menu.picker.options : []
                Rectangle {
                    objectName: menu.picker.objectName + "-" + index
                    width: menu.picker.width
                    height: 48*u
                    color: index === menu.picker.current ? "#34616e" : "#244659"
                    Text {
                        anchors.centerIn: parent
                        color: "white"
                        font.pixelSize: 16*u
                        text: modelData
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.pickOption(index)
                    }
                }
            }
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
            height: 72*u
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
                    objectName: "appIcon"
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
                    font.pixelSize: 18*u
                }
                Text {
                    width: parent.width
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 14*u
                    color: row.reason ? "#ffbf98" : "#c5d8e2"
                    text: {
                        if (row.appRow) {
                            if (row.entry.mode !== "Normal")
                                return row.entry.mode === "None" ? "Sandbox disabled" : (row.entry.mode || "Unknown")
                            if (filter) return key
                            return row.entry.granted + " granted · " + row.entry.requested + " requested"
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
                    if (detail) return modified ? (selected ? "Grant +" : "Revoke −") : selected ? "Granted" : "Not granted"
                    if (grouped) return row.entry.count + (row.entry.count === 1 ? " app  ›" : " apps  ›")
                    if (filter) return row.entry.allowed ? "Granted" : "Not granted"
                    return row.entry.risk ? row.entry.risk + " high risk" : "›"
                }
                color: (detail && !selected) || (row.appRow && (filter ? !row.entry.allowed : row.entry.risk)) ? "#ffbf98" : "#77e3cc"
                font.pixelSize: (row.appRow && !filter && !row.entry.risk ? 26 : 15)*u
            }
            Rectangle {
                visible: grouped && !detail && tab === 2
                anchors { left: parent.left; leftMargin: 14*u; bottom: parent.bottom; bottomMargin: 3*u }
                height: 3*u
                radius: height/2
                width: visible ? (parent.width - 28*u)*row.entry.count/Math.max(1,catalog.affected) : 0
                color: "#edaa78"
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
        visible: detail || !!filter
        height: visible ? 48*u : 0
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
            visible: detail
            width: 164*u
            primary: true
            label: s.dirty ? "Apply changes" : "Refresh"
            onTriggered: s.dirty ? manager.apply() : detail ? manager.open(s.id) : manager.refresh()
        }
    }
}
