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



    Item {
        anchors.fill: parent
        z: 999
        visible: AppManager.busy

        Rectangle {
            anchors.fill: parent
            color: Qt.rgba(0, 0, 0, 0.4)
        }

        Rectangle {
            anchors.centerIn: parent

            radius: 10
            color: palette.window
            border.color: Qt.rgba(1, 1, 1, 0.08)

            implicitWidth: 280
            implicitHeight: 120

            Column {
                anchors.centerIn: parent
                spacing: 12

                BusyIndicator {
                    running: AppManager.busy
                    width: 64
                    height: 64
                    anchors.horizontalCenter: parent.horizontalCenter
                }

                Label {
                    text: AppManager.busyMessage
                    horizontalAlignment: Text.AlignHCenter
                    width: parent.width
                }
            }
        }
    }
}
