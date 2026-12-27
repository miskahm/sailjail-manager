import QtQuick 2.6
import Sailfish.Silica 1.0

Item {
    id: summary
    property int count: (manager.state.apps || []).length
    Column {
        anchors.centerIn: parent
        width: parent.width
        spacing: summary.width * 0.045
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "SailJail"
            color: palette.primaryColor
            font.pixelSize: summary.width * 0.15
        }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: manager.state.error ? "Unavailable" : summary.count + " apps"
            color: palette.highlightColor
            font.pixelSize: summary.width * 0.11
        }
    }
}
