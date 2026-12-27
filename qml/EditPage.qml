import QtQuick 2.6
import Sailfish.Silica 1.0
import "Catalog.js" as Catalog
import "Activity.js" as Events

Page {
    id: page
    objectName: status === PageStatus.Active ? "main" : ""
    property string appId
    property string appName
    readonly property var s: manager.state.id === appId ? manager.state : ({busy:true})
    readonly property var permissions: {
        var names = (s.requested || []).slice()
        var granted = s.granted || []
        for (var i = 0; i < granted.length; ++i)
            if (names.indexOf(granted[i]) < 0) names.push(granted[i])
        return names
    }
    backNavigation: !s.busy && !s.dirty
    function goBack() { pageStack.pop() }

    // Silica also triggers remorse actions on page teardown. Defer the
    // request to this page's event loop so a closing page cannot submit it.
    RemorsePopup {
        id: remorse
        objectName: "remorse"
        onCanceled: manager.discard()
    }
    Timer {
        id: submit
        interval: 0
        onTriggered: {
            if (page.status === PageStatus.Active && page.s.dirty)
                manager.apply()
        }
    }

    SilicaFlickable {
        enabled: !remorse.active && !submit.running
        anchors.fill: parent
        contentHeight: content.height
        PullDownMenu {
            MenuItem {
                text: "Refresh"
                enabled: !page.s.busy && !page.s.dirty
                onClicked: manager.open(page.appId)
            }
        }
        Column {
            id: content
            width: parent.width
            PageHeader { title: page.appName; description: page.appId }
            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                font.pixelSize: Theme.fontSizeSmall
                color: page.palette.highlightColor
                text: {
                    var s = page.s
                    if (s.busy) return "Contacting SailJail…"
                    if (s.error || s.message) return s.error || s.message
                    if (s.mode === "None") return "Sandbox disabled"
                    if (s.mode === "Compatibility") return "Read only · Default sandbox profile"
                    if (s.mode !== "Normal") return "Unknown sandbox status"
                    if (!page.permissions.length) return "No requested permissions"
                    if (s.launchState === 0) return "Read only · Launch not yet approved"
                    if (s.launchState === 2) return "Read only · Launch blocked"
                    if (!s.editable) return "Read only · Permission changes unavailable"
                    return s.dirty ? "Review changes before applying." : "Select permissions to grant or revoke."
                }
            }
            SectionHeader { visible: page.permissions.length > 0; text: "Permissions" }
            Repeater {
                model: page.permissions
                TextSwitch {
                    objectName: "row-" + modelData
                    readonly property bool listed: (page.s.requested || []).indexOf(modelData) >= 0
                    readonly property bool granted: (page.s.granted || []).indexOf(modelData) >= 0
                    text: modelData
                    checked: (page.s.draft || []).indexOf(modelData) >= 0
                    automaticCheck: false
                    enabled: !!page.s.editable && !page.s.busy && listed
                    description: {
                        if (!listed) return "Outside request · Read only"
                        var reason = Catalog.reason(modelData)
                        var state = checked !== granted ? (checked ? "Grant on apply" : "Revoke on apply")
                                                       : checked ? "Granted" : "Not granted"
                        var note = Events.last(activity.state, manager.state.catalog, page.appId, modelData)
                        return state + (reason ? " · " + reason : "") + (note ? "\n" + note : "")
                    }
                    onClicked: manager.toggle(modelData)
                }
            }
            Item { width: 1; height: Theme.paddingLarge }
            Button {
                objectName: "apply"
                visible: !!page.s.dirty
                anchors.horizontalCenter: parent.horizontalCenter
                enabled: !page.s.busy
                text: "Apply changes"
                onClicked: remorse.execute("Changing permissions", function() {
                    submit.start()
                })
            }
            BackgroundItem {
                objectName: page.s.dirty ? "discard" : "undo"
                visible: !!page.s.dirty || !!page.s.undo
                enabled: !page.s.busy
                Label {
                    anchors.centerIn: parent
                    color: page.palette.highlightColor
                    text: page.s.dirty ? "Discard changes" : "Restore previous grants"
                }
                onClicked: page.s.dirty ? manager.discard() : manager.undo()
            }
            Item { width: 1; height: Theme.paddingLarge }
        }
        VerticalScrollDecorator {}
    }
    PageBusyIndicator { running: !!page.s.busy }
}
