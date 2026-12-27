import QtQuick 2.6

Rectangle {
    id: picker
    property string prefix
    property var options
    property int current
    property real unit: 1
    property bool expanded: false
    signal selected(int choice)
    height: 42*unit
    radius: 11*unit
    color: expanded ? "#2a5263" : "#1a3547"
    Text {
        anchors.centerIn: parent
        color: "#b9f4e8"
        font.pixelSize: 16*unit
        text: picker.prefix + picker.options[picker.current] + "  ▾"
    }
    MouseArea { anchors.fill: parent; onClicked: picker.expanded = !picker.expanded }
}
