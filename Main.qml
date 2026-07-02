import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import "qml"

ApplicationWindow {
    id: window
    width: 900
    height: 600
    visible: true
    title: "Steam Cleaner"

    Component.onCompleted: SteamManager.scan()

    property var colWidths: [120, 250, 80, 120, 120]
    property var colTitles: ["App ID", "Name", "Type", "Shader", "Compat"]

    Rectangle {
        id: topBar
        height: 48
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top

        color: palette.window

        RowLayout {
            anchors.fill: parent
            anchors.margins: 8
            spacing: 8

            Item { Layout.fillWidth: true }

            BusyIndicator {
                running: SteamManager.scanning
                visible: running
                Layout.alignment: Qt.AlignVCenter
            }

            IconButton {
                iconKind: "\uf021"
                ToolTip.visible: hovered
                ToolTip.text: "Rescan Steam libraries"
                enabled: !SteamManager.scanning
                onClicked: SteamManager.scan()
            }
        }
    }

    Item {
        anchors.top: topBar.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right

        Rectangle {
            id: header
            height: 36
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right

            z: 10
            color: palette.mid

            Row {
                anchors.fill: parent
                anchors.margins: 8
                spacing: 0

                Repeater {
                    model: colTitles

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: colWidths[index]
                        height: header.height
                        color: "transparent"

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: modelData
                            color: palette.text
                            font.bold: true
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        TableView {
            id: table
            anchors.top: header.bottom
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.right: parent.right

            z: 1
            clip: true

            model: SteamManager.model

            delegate: Item {
                implicitHeight: 36
                implicitWidth: table.width

                required property string appId
                required property string name
                required property int type
                required property int shaderSize
                required property int compatSize
                required property int row
                required property int column

                property var values: [appId, name, type, shaderSize, compatSize]

                Rectangle {
                    visible: column === 0
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    x: 0
                    width: table.width
                    z: -1

                    color: row % 2 === 0
                           ? palette.base
                           : palette.alternateBase
                }

                Repeater {
                    model: values.length

                    Text {
                        x: {
                            let offset = 0
                            for (let i = 0; i < index; i++)
                                offset += colWidths[i]
                            return offset + 8
                        }

                        width: colWidths[index]
                        anchors.verticalCenter: parent.verticalCenter

                        text: values[index]
                        color: palette.text
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }
}