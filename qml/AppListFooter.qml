import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    property bool hasSelection: AppManager.model.selectedCount > 0

    visible: hasSelection
    height: hasSelection ? 64 : 0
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

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12

        Label {
            text: AppManager.model.selectedCount + " selected"
            color: palette.text
            font.pixelSize: 14
        }

        Item {
            Layout.fillWidth: true
        }

        GridLayout {
            columns: 3
            columnSpacing: 6
            rowSpacing: 2

            Text {
                text: formatBytes(AppManager.model.selectedCompatSize)
                color: palette.text
                font.pixelSize: 14
                horizontalAlignment: Text.AlignRight
                Layout.alignment: Qt.AlignRight
            }

            Text {
                text: "/compatdata"
                color: palette.text
                opacity: 0.6
                font.pixelSize: 11
            }

            Item {
                width: 20
                height: 20
            }

            Text {
                text: formatBytes(AppManager.model.selectedShaderSize)
                color: palette.text
                font.pixelSize: 14
                horizontalAlignment: Text.AlignRight
                Layout.alignment: Qt.AlignRight
            }

            Text {
                text: "/shadercache"
                color: palette.text
                opacity: 0.6
                font.pixelSize: 11
            }

            Item {
                width: 20
                height: 20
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
