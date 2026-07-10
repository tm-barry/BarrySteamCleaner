import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import "qml"

ApplicationWindow {
    id: window
    width: 540
    minimumWidth: 350
    height: 680
    visible: true
    title: "BarrySteamCleaner"

    Component.onCompleted: SteamManager.scan()

    Rectangle {
        id: topBar
        height: 48
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        color: palette.window

        RowLayout {
            anchors.fill: parent
            anchors.margins: 8

            ComboBox {
                id: filterBox
                enabled: !SteamManager.scanning
                model: ["All", "Has Data", "Steam", "Non-Steam", "Orphan"]
                currentIndex: SteamManager.model.filter
                onCurrentIndexChanged: SteamManager.model.filter = currentIndex

                Layout.preferredWidth: 110
                Layout.maximumWidth: Layout.preferredWidth
                Layout.minimumWidth: Layout.preferredWidth
            }

            ComboBox {
                id: sortByBox
                enabled: !SteamManager.scanning
                model: ["Name", "AppId", "Compat Size", "Shader Size"]
                currentIndex: SteamManager.model.sortBy
                onCurrentIndexChanged: SteamManager.model.sortBy = currentIndex

                Layout.preferredWidth: 115
                Layout.maximumWidth: Layout.preferredWidth
                Layout.minimumWidth: Layout.preferredWidth
            }

            IconButton {
                iconKind: SteamManager.model.sortDescending ? "\uf063" : "\uf062"
                ToolTip.text: SteamManager.model.sortDescending ? "Sort descending" : "Sort ascending"
                ToolTip.visible: hovered && enabled
                enabled: !SteamManager.scanning
                onClicked: {
                    SteamManager.model.sortDescending = !SteamManager.model.sortDescending;
                }
            }

            Item {
                Layout.fillWidth: true
            }

            IconButton {
                iconKind: "\uf021"
                ToolTip.text: "Rescan Steam libraries"
                ToolTip.visible: hovered && enabled
                enabled: !SteamManager.scanning
                onClicked: SteamManager.scan()
            }
        }
    }

    ListView {
        id: list
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right

        model: SteamManager.model
        clip: true
        spacing: 5

        leftMargin: 8
        rightMargin: 8
        topMargin: 8
        bottomMargin: 8

        delegate: Rectangle {
            width: list.width - 16
            height: 92
            radius: 10
            smooth: true

            color: hovered ? Qt.darker(palette.highlight, 1.20) : palette.base
            border.color: Qt.rgba(1, 1, 1, 0.06)
            border.width: 1

            property bool hovered: false

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                onEntered: parent.hovered = true
                onExited: parent.hovered = false
            }

            required property string appId
            required property string name
            required property int type
            required property int shaderSize
            required property int compatSize
            required property string shaderCachePath
            required property string compatDataPath
            required property bool hasShaderCache
            required property bool hasCompatData

            // LEFT SIDE
            Column {
                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                spacing: 2
                width: parent.width

                Text {
                    text: name
                    color: palette.text
                    font.pixelSize: 16
                    elide: Text.ElideRight
                    width: parent.width - 20
                }

                Text {
                    text: appId
                    color: palette.text
                    opacity: 0.7
                    font.pixelSize: 12
                }

                Rectangle {
                    width: 90
                    height: 18
                    radius: 4

                    color: type === 0 ? "#2d6cdf" : type === 1 ? "#4caf50" : "#9e9e9e"

                    Text {
                        anchors.centerIn: parent
                        text: type === 0 ? "Steam" : type === 1 ? "Non-Steam" : "Orphan"

                        color: "white"
                        font.pixelSize: 11
                    }
                }
            }

            // RIGHT SIDE
            Column {
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8

                GridLayout {
                    columns: 3
                    columnSpacing: 6
                    rowSpacing: 2

                    Text {
                        text: formatBytes(compatSize)
                        color: palette.text
                        opacity: hasCompatData ? 1 : 0.5
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignRight
                        Layout.alignment: Qt.AlignRight
                    }

                    Text {
                        text: "/compatdata"
                        color: palette.text
                        opacity: hasCompatData ? 0.6 : 0.3
                        font.pixelSize: 11
                    }

                    IconButton {
                        iconKind: "\uf07b"
                        iconSize: 10
                        implicitHeight: 20
                        implicitWidth: 20
                        ToolTip.text: "Open compatdata"
                        ToolTip.visible: hovered && enabled
                        enabled: !SteamManager.scanning && hasCompatData
                        onClicked: {
                            SteamManager.openFolder(compatDataPath)
                        }
                    }

                    Text {
                        text: formatBytes(shaderSize)
                        color: palette.text
                        opacity: hasShaderCache ? 1 : 0.5
                        font.pixelSize: 14
                        horizontalAlignment: Text.AlignRight
                        Layout.alignment: Qt.AlignRight
                    }

                    Text {
                        text: "/shadercache"
                        color: palette.text
                        opacity: hasShaderCache ? 0.6 : 0.3
                        font.pixelSize: 11
                    }

                    IconButton {
                        iconKind: "\uf07b"
                        iconSize: 10
                        implicitHeight: 20
                        implicitWidth: 20
                        ToolTip.text: "Open shadercache"
                        ToolTip.visible: hovered && enabled
                        enabled: !SteamManager.scanning && hasShaderCache
                        onClicked: {
                            SteamManager.openFolder(shaderCachePath)
                        }
                    }
                }
            }
        }

        Item {
            anchors.fill: parent
            visible: !SteamManager.scanning && list.count === 0

            Column {
                anchors.centerIn: parent
                spacing: 8

                Text {
                    text: "No Steam data found"
                    color: palette.text
                    opacity: 0.7
                    font.pixelSize: 16
                    anchors.horizontalCenter: parent.horizontalCenter
                }

                Text {
                    text: "Try rescanning your libraries"
                    color: palette.text
                    opacity: 0.5
                    font.pixelSize: 12
                }
            }
        }
    }

    Item {
        anchors.fill: parent
        z: 999
        visible: SteamManager.scanning

        Rectangle {
            anchors.fill: parent
            color: Qt.rgba(0, 0, 0, 0.4)
        }

        BusyIndicator {
            anchors.centerIn: parent
            running: true
            width: 64
            height: 64
        }
    }

    // ----------------------------
    // Helpers
    // ----------------------------
    function formatBytes(bytes) {
        if (!bytes || bytes === 0)
            return "0 B";

        const k = 1024;
        const sizes = ["B", "KB", "MB", "GB", "TB"];
        const i = Math.floor(Math.log(bytes) / Math.log(k));

        return (bytes / Math.pow(k, i)).toFixed(1) + " " + sizes[i];
    }
}
