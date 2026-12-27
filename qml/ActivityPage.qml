import QtQuick 2.6
import Sailfish.Silica 1.0
import "Activity.js" as Events

Page {
    id: page
    objectName: status === PageStatus.Active ? "main" : ""
    readonly property bool activityPage: true
    function goBack() { pageStack.pop() }
    readonly property var history: activity.state
    readonly property int margin: Theme.horizontalPageMargin
    readonly property string summary: {
        var rows = history.rows, recent = 0
        for (var i = 0; i < rows.length; ++i)
            if (!rows[i].end || rows[i].end > history.now - 604800000) ++recent
        if (history.days === 30) return recent + " in 7 days  ·  " + rows.length + " in 30 days"
        return rows.length + (history.days === 7 ? " in 7 days" : " in 24 hours")
    }
    RemorsePopup { id: remorse }
    SilicaListView {
        anchors.fill: parent
        model: page.history.rows
        PullDownMenu {
            MenuItem {
                text: "Clear history"
                enabled: page.history.rows.length > 0
                onClicked: remorse.execute("Clearing activity history", function() { activity.clear() })
            }
        }
        header: Column {
            width: parent.width
            PageHeader { title: "Activity history" }
            TextSwitch {
                objectName: "monitor"
                text: "Monitor in background"
                description: "Save playback and microphone stream activity and location requests on this phone, even when the app is closed."
                automaticCheck: false
                checked: page.history.enabled
                onClicked: activity.enable(!checked)
            }
            TextSwitch {
                objectName: "extended"
                visible: page.history.enabled
                text: "Extended monitoring"
                description: "Check SailJail apps every 4 seconds for camera previews, TCP connections and files open in Documents, Downloads, Pictures, Music and Videos."
                automaticCheck: false
                checked: page.history.extended
                onClicked: activity.extend(!checked)
            }
            Label {
                x: page.margin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: page.palette.highlightColor
                font.pixelSize: Theme.fontSizeSmall
                text: page.history.warning || "Short events can be missed. Requests may fail. No audio, coordinates, filenames or addresses are saved."
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                visible: page.history.enabled && !page.history.running
                text: "Retry monitor"
                onClicked: activity.retry()
            }
            TextSwitch {
                objectName: "showCover"
                visible: page.history.enabled
                text: "Show latest activity on cover"
                automaticCheck: false
                checked: page.history.cover
                onClicked: activity.showCover(!checked)
            }
            ComboBox {
                label: "Keep events for"
                currentIndex: page.history.days === 1 ? 0 : page.history.days === 7 ? 1 : 2
                menu: ContextMenu {
                    MenuItem { text: "24 hours"; onClicked: activity.retain(1) }
                    MenuItem { text: "7 days"; onClicked: activity.retain(7) }
                    MenuItem { text: "30 days"; onClicked: activity.retain(30) }
                }
            }
            SectionHeader { text: "Events  ·  " + page.summary }
            Label {
                visible: !page.history.rows.length
                x: page.margin
                width: parent.width - 2*x
                wrapMode: Text.Wrap
                color: page.palette.secondaryColor
                text: page.history.enabled ? "No activity observed yet" : "Monitoring is off. Earlier activity cannot be recovered."
            }
        }
        delegate: ListItem {
            contentHeight: Theme.itemSizeMedium
            enabled: false
            Column {
                x: page.margin
                width: parent.width - 2*x
                anchors.verticalCenter: parent.verticalCenter
                Label {
                    width: parent.width
                    textFormat: Text.PlainText
                    text: Events.client(manager.state.catalog, modelData.app).name
                    truncationMode: TruncationMode.Fade
                }
                Label {
                    width: parent.width
                    text: Events.title(modelData) + " · " + Events.when(modelData, page.history, false)
                    color: !modelData.end && page.history.running ? page.palette.highlightColor : page.palette.secondaryColor
                    font.pixelSize: Theme.fontSizeExtraSmall
                    truncationMode: TruncationMode.Fade
                }
            }
        }
        VerticalScrollDecorator {}
    }
}
