import QtQuick 2.6
import Sailfish.Silica 1.0

ApplicationWindow {
    id: window
    function openHistory() {
        window.activate()
        if (!manager.state.dirty && !manager.state.busy && pageStack.currentPage &&
                !pageStack.currentPage.activityPage)
            pageStack.push(Qt.resolvedUrl("ActivityPage.qml"))
    }
    allowedOrientations: Orientation.Portrait
    initialPage: Component { BrowsePage {} }
    cover: Component {
        CoverBackground {
            CoverSummary {
                width: parent.width
                height: parent.height * 0.76
            }
            CoverActionList {
                CoverAction {
                    iconSource: "image://theme/icon-cover-subview"
                    onTriggered: window.openHistory()
                }
                CoverAction {
                    iconSource: activity.state.enabled ? "image://theme/icon-cover-pause" : "image://theme/icon-cover-play"
                    onTriggered: {
                        if (activity.state.enabled) activity.enable(false)
                        else if (activity.state.configured) activity.enable(true)
                        else window.openHistory()
                    }
                }
            }
        }
    }
}
