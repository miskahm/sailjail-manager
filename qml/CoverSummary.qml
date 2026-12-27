import QtQuick 2.6
import Sailfish.Silica 1.0
import "Activity.js" as Events

Item {
    id: summary
    readonly property var history: activity.state
    readonly property var latest: history.enabled && history.cover && history.rows.length ? history.rows[0] : null
    readonly property string statusText: !history.enabled ? "Monitoring off" :
        !history.running ? "Monitor stopped" : history.warning ? "Limited monitoring" :
        history.extended ? "Extended monitor" : "Monitoring on"
    Column {
        anchors.centerIn: parent
        width: parent.width * 0.94
        spacing: summary.width * 0.035
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            color: palette.highlightColor
            text: summary.statusText
            font.pixelSize: summary.width * 0.087
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            text: summary.latest ? Events.client(manager.state.catalog, summary.latest.app).name : "SailJail"
            font.pixelSize: summary.width * 0.125
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: summary.latest ? Events.title(summary.latest) :
                  !summary.history.enabled ? (manager.state.apps || []).length + " apps" :
                  !summary.history.cover ? "Activity hidden" :
                  !summary.history.running ? "Open to retry" : "No events yet"
            font.pixelSize: summary.width * 0.085
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !!summary.latest
            text: summary.latest ? Events.when(summary.latest, summary.history, true) : ""
            color: palette.highlightColor
            font.pixelSize: summary.width * 0.095
        }
    }
}
