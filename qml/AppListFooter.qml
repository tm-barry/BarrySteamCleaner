import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    property bool hasSelection: AppManager.model.selectedCount > 0

    visible: hasSelection
    height: hasSelection ? 96 : 0
    opacity: hasSelection ? 1 : 0

    anchors.left: parent.left
    anchors.right: parent.right
    anchors.bottom: parent.bottom

    color: palette.window
    clip: true

    Behavior on height {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 100
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 1
        color: palette.text
        opacity: 0.12
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        Label {
            text: AppManager.model.selectedCount + " selected"
            color: palette.text
            font.pixelSize: 14
            Layout.alignment: Qt.AlignVCenter
        }

        Item {
            Layout.fillWidth: true
        }

        Column {
            spacing: 6
            Layout.alignment: Qt.AlignVCenter | Qt.AlignRight

            DeleteCard {
                text: "/compatdata"
                sizeText: formatBytes(AppManager.model.selectedCompatSize)

                enabled: AppManager.model.selectedHasCompatData

                onClicked: {
                    // TODO
                    // AppManager.deleteSelectedCompatData()
                }
            }

            DeleteCard {
                text: "/shadercache"
                sizeText: formatBytes(AppManager.model.selectedShaderSize)

                enabled: AppManager.model.selectedHasShaderCache

                onClicked: {
                    // TODO
                    // AppManager.deleteSelectedShaderCache()
                }
            }
        }
    }

    function formatBytes(bytes) {
        if (!bytes || bytes === 0)
            return "0 B";

        const k = 1024;
        const sizes = ["B", "KB", "MB", "GB", "TB"];
        const i = Math.floor(Math.log(bytes) / Math.log(k));

        return (bytes / Math.pow(k, i)).toFixed(1) + " " + sizes[i];
    }
}