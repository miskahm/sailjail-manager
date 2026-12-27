import QtQuick 2.6

Rectangle {
    id: root
    color: "#0d1d2b"
    readonly property real u: width / 390
    readonly property var s: manager.state
    readonly property bool detail: !!s.id
    readonly property var rows: {
        if (detail) return s.requested || []
        var apps = s.apps || []
        var query = search.text.toLowerCase().trim()
        if (!query) return apps
        var matches = []
        for (var i = 0; i < apps.length; ++i)
            if (apps[i].toLowerCase().indexOf(query) !== -1) matches.push(apps[i])
        return matches
    }
    readonly property string hint: {
        if (s.busy) return "Contacting SailJail…"
        if (s.error) return "State unknown. " + s.error
        if (!detail) return rows.length ? rows.length + " applications · Select one to inspect" : "No applications found"
        if (s.mode === "None") return "Sandbox disabled"
        if (s.mode !== "Normal") return "Read only · " + (s.mode || "Unknown sandbox status")
        if (s.message) return s.message
        if (!s.editable) return "Read only · Launch approval or authorization required"
        if (!rows.length) return "No requested permissions"
        return s.dirty ? "Review the highlighted changes before applying." : "Tap a permission to change its grant."
    }
    Component.onCompleted: manager.refresh()
    Column {
        id: header
        x: 20*u
        width: parent.width - 40*u
        spacing: 9*u
        Item { width: 1; height: 14*u }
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
            text: detail ? (s.name || s.id) : "Applications"
            color: "white"
            width: parent.width
            elide: Text.ElideRight
            font.pixelSize: 29*u
            font.bold: true
        }
        Text {
            width: parent.width
            text: root.hint
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 4
            elide: Text.ElideRight
            color: s.error ? "#ffb594" : "#b8cbd7"
            font.pixelSize: 15*u
        }
        Rectangle {
            visible: !detail && !!s.apps
            width: parent.width
            height: 46*u
            color: "#172f40"
            radius: 10*u
            TextInput {
                id: search
                objectName: "search"
                anchors.fill: parent
                anchors.margins: 10*u
                verticalAlignment: TextInput.AlignVCenter
                font.pixelSize: 17*u
                color: "white"
                clip: true
                onAccepted: focus = false
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: !search.text && !search.activeFocus
                    text: "Filter by application ID"
                    font: search.font
                    color: "#b8cbd7"
                }
            }
        }
    }
    ListView {
        anchors { top: header.bottom; bottom: footer.top; left: parent.left; right: parent.right; margins: 12*u }
        clip: true
        spacing: 5*u
        model: root.rows
        delegate: Rectangle {
            objectName: "row-" + modelData
            width: ListView.view.width
            height: 62*u
            radius: 11*u
            property bool granted: (s.granted || []).indexOf(modelData) >= 0
            property bool selected: (s.draft || []).indexOf(modelData) >= 0
            property bool modified: granted !== selected
            color: press.pressed ? "#285365" : modified ? "#244553" : "#172f40"
            border.color: modified ? "#77e3cc" : "transparent"
            Text {
                anchors { left: parent.left; leftMargin: 15*u; right: status.left; rightMargin: 8*u; verticalCenter: parent.verticalCenter }
                text: modelData
                textFormat: Text.PlainText
                elide: Text.ElideMiddle
                color: "white"
                font.pixelSize: 17*u
            }
            Text {
                id: status
                anchors { right: parent.right; rightMargin: 15*u; verticalCenter: parent.verticalCenter }
                text: !detail ? "›" : modified ? (selected ? "Grant +" : "Revoke −") : selected ? "Granted" : "Denied"
                color: selected || !detail ? "#77e3cc" : "#f4bca7"
                font.pixelSize: (detail ? 15 : 26)*u
            }
            MouseArea {
                id: press
                anchors.fill: parent
                enabled: !s.busy && (!detail || !!s.editable)
                onClicked: {
                    search.focus = false
                    if (detail) manager.toggle(modelData)
                    else manager.open(modelData)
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
            visible: detail
            width: 90*u
            label: s.dirty ? "Discard" : "Back"
            onTriggered: s.dirty ? manager.discard() : manager.refresh()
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
