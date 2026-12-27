import QtQuick 2.6
import Sailfish.Silica 1.0
import "Activity.js" as Events

Item {
    id: summary
    readonly property var history: activity.state
    readonly property var latest: history.enabled && history.cover && history.rows.length ? history.rows[0] : null
    Column {
        anchors.centerIn: parent
        width: parent.width * 0.94
        spacing: summary.width * 0.045
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            textFormat: Text.PlainText
            truncationMode: TruncationMode.Fade
            text: summary.latest ? Events.client(manager.state.catalog, summary.latest.app).name : "SailJail"
            font.pixelSize: summary.width * (summary.latest ? 0.115 : 0.15)
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: summary.latest ? Events.title(summary.latest) :
                  manager.state.error ? "Unavailable" : (manager.state.apps || []).length + " apps"
            color: palette.highlightColor
            font.pixelSize: summary.width * (summary.latest ? 0.085 : 0.11)
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !!summary.latest
            text: summary.latest ? Events.when(summary.latest, summary.history, true) : ""
            font.pixelSize: summary.width * 0.095
        }
    }
}
