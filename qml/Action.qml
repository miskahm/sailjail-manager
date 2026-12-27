import QtQuick 2.6

Rectangle {
    id: action
    property string label
    property bool primary: false
    signal triggered()
    height: parent.height
    radius: height / 3
    color: touch.pressed ? "#69bbb7" : primary ? "#77e3cc" : "#254050"
    opacity: enabled ? 1 : 0.45
    Text {
        anchors.centerIn: parent
        color: action.primary ? "#10252f" : "white"
        font.pixelSize: parent.height * 0.35
        text: action.label
    }
    MouseArea { id: touch; anchors.fill: parent; onClicked: action.triggered() }
}
