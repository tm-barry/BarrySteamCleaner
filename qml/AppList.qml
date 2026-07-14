import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

import "utils"

Item {
    Component.onCompleted: AppManager.scan()

    FormatterUtil {
        id: formatter
    }

    AppListHeader {
        id: appListHeader
    }

    ListView {
        id: list
        anchors.top: appListHeader.bottom
        anchors.bottom: appListFooter.top
        anchors.left: parent.left
        anchors.right: parent.right

        model: AppManager.model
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

            color: selected ? Qt.darker(palette.highlight, 1.35) : hovered ? Qt.lighter(palette.base, 1.10) : palette.base
            border.color: selected ? Qt.darker(palette.highlight, 1.15) : Qt.rgba(1, 1, 1, 0.06)
            border.width: 1

            property bool hovered: false

            // Selected accent bar
            Rectangle {
                width: selected ? 4 : 0
                height: parent.height - 16
                radius: 2

                anchors.left: parent.left
                anchors.leftMargin: 4
                anchors.verticalCenter: parent.verticalCenter

                color: palette.highlight

                Behavior on width {
                    NumberAnimation {
                        duration: 100
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true

                onEntered: parent.hovered = true
                onExited: parent.hovered = false

                onClicked: {
                    AppManager.model.toggleSelected(appId);
                }
            }

            required property string appId
            required property string name
            required property int type
            required property int shaderSize
            required property int compatSize
            required property string shaderCachePaths
            required property string compatDataPaths
            required property bool hasShaderCache
            required property bool hasCompatData
            required property bool selected

            Column {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                anchors.topMargin: 8
                anchors.bottomMargin: 8
                spacing: 2

                // Top Row - App Name
                Row {
                    width: parent.width
                    height: 22

                    Text {
                        id: nameText

                        width: parent.width

                        text: name
                        color: palette.text
                        font.pixelSize: 16

                        elide: Text.ElideRight

                        ToolTip.visible: truncated && hovered
                        ToolTip.text: name
                    }
                }

                // Bottom Row - Details
                Item {
                    width: parent.width
                    height: 42

                    // Left (appid and badge)
                    Column {
                        width: parent.width - storageColumn.width
                        spacing: 6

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

                    // Right (compatdata & shadercache)
                    Column {
                        id: storageColumn
                        anchors.right: parent.right

                        GridLayout {
                            columns: 3
                            columnSpacing: 6
                            rowSpacing: 4

                            Text {
                                text: formatter.formatBytes(compatSize)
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
                                iconSize: 12
                                implicitHeight: 24
                                implicitWidth: 24

                                ToolTip.text: "Open compatdata"
                                ToolTip.visible: hovered && enabled

                                enabled: !AppManager.busy && hasCompatData

                                onClicked: {
                                    AppManager.openFolders(compatDataPaths);
                                }
                            }

                            Text {
                                text: formatter.formatBytes(shaderSize)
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
                                iconSize: 12
                                implicitHeight: 24
                                implicitWidth: 24

                                ToolTip.text: "Open shadercache"
                                ToolTip.visible: hovered && enabled

                                enabled: !AppManager.busy && hasShaderCache

                                onClicked: {
                                    AppManager.openFolders(shaderCachePaths);
                                }
                            }
                        }
                    }
                }
            }
        }

        Item {
            anchors.fill: parent
            visible: !AppManager.busy && list.count === 0

            Column {
                anchors.centerIn: parent
                spacing: 8

                Text {
                    text: emptyMessage()
                    color: palette.text
                    opacity: 0.7
                    font.pixelSize: 16
                    anchors.horizontalCenter: parent.horizontalCenter

                    function emptyMessage() {
                        switch (AppManager.model.filter) {
                        case 0: // All
                            return "No Steam data found";
                        case 1: // HasData
                            return "No games with data found";
                        case 2: // Steam
                            return "No Steam games found";
                        case 3: // NonSteam
                            return "No non-Steam games found";
                        case 4: // Orphan
                            return "No orphaned entries found";
                        }

                        return "No data found";
                    }
                }

                Text {
                    text: emptySubMessage()
                    color: palette.text
                    opacity: 0.5
                    font.pixelSize: 12

                    function emptySubMessage() {
                        switch (AppManager.model.filter) {
                        case 0:
                            return "Try rescanning your libraries";
                        default:
                            return "Try rescanning your libraries or changing the filter";
                        }
                    }
                }
            }
        }
    }

    AppListFooter {
        id: appListFooter
    }
}
