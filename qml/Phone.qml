import QtQuick 2.6
import Sailfish.Silica 1.0

ApplicationWindow {
    initialPage: Component {
        Page {
            Main { anchors.fill: parent }
        }
    }
    cover: Component {
        CoverBackground {
            CoverSummary { anchors.fill: parent }
        }
    }
}
