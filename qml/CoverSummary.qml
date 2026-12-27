import QtQuick 2.6

Item {
    id: summary
    property int count: (manager.state.apps || []).length
    Column {
        anchors.centerIn: parent
        width: parent.width
        spacing: summary.width * 0.045
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "SailJail"
            color: "white"
            font.pixelSize: summary.width * 0.15
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: manager.state.error ? "Unavailable" : summary.count + " apps"
            color: "#77e3cc"
            font.pixelSize: summary.width * 0.11
        }
    }
}
