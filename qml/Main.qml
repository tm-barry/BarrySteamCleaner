import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: window
    width: 540
    minimumWidth: 480
    height: 680
    minimumHeight: 480
    visible: true
    title: "BarrySteamCleaner"

    About {
        id: aboutDialog
        parent: Overlay.overlay
    }

    AppList {
        id: appList
        width: Math.min(window.width, 900)
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
    }
}
