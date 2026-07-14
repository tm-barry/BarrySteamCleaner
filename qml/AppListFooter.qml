import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import QtQuick.Dialogs

import "utils"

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

    FormatterUtil {
        id: formatter
    }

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
                sizeText: formatter.formatBytes(AppManager.model.selectedCompatSize)

                enabled: AppManager.model.selectedHasCompatData

                onClicked: {
                    deleteSelected('compat');
                }
            }

            DeleteCard {
                text: "/shadercache"
                sizeText: formatter.formatBytes(AppManager.model.selectedShaderSize)

                enabled: AppManager.model.selectedHasShaderCache

                onClicked: {
                    deleteSelected('shader');
                }
            }
        }
    }

    Dialog {
        id: deleteDialog

        property string deleteKind: ""
        property string message: ""
        property string deleteSize: ""

        modal: true
        focus: true
        title: ""
        width: 420
        parent: Overlay.overlay
        anchors.centerIn: Overlay.overlay

        contentItem: Column {
            width: deleteDialog.width - 32
            spacing: 12

            Text {
                width: parent.width
                text: deleteDialog.message
                wrapMode: Text.WordWrap
                color: palette.text
            }

            Text {
                width: parent.width
                text: qsTr("Size to delete: ") + deleteDialog.deleteSize
                color: palette.text
                opacity: 0.7
                font.pixelSize: 13
            }
        }

        footer: Item {
            implicitHeight: buttons.implicitHeight + 12

            RowLayout {
                id: buttons

                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                anchors.bottomMargin: 12

                spacing: 8

                Button {
                    onClicked: deleteDialog.reject()

                    contentItem: RowLayout {
                        spacing: 6

                        Icon {
                            iconKind: "\uf00d"
                            iconSize: 12
                        }

                        Text {
                            text: qsTr("Cancel")
                            color: parent.parent.palette.buttonText
                            font.pixelSize: 14
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                }

                Button {
                    onClicked: deleteDialog.accept()

                    contentItem: RowLayout {
                        spacing: 6

                        Icon {
                            iconKind: "\uf00c"
                            iconSize: 12
                        }

                        Text {
                            text: qsTr("Yes")
                            color: parent.parent.palette.buttonText
                            font.pixelSize: 14
                        }
                    }
                }
            }
        }

        onAccepted: {
            switch (deleteKind) {
            case "compat":
                AppManager.deleteSelectedCompatData();
                break;
            case "shader":
                AppManager.deleteSelectedShaderCache();
                break;
            }

            deleteKind = "";
        }

        onRejected: {
            deleteKind = "";
        }
    }

    function deleteSelected(kind) {
        deleteDialog.deleteKind = kind;

        switch (kind) {
        case "compat":
            deleteDialog.title = qsTr("Delete compatdata");
            deleteDialog.message = qsTr("Delete the selected compatdata folders? This will remove Proton compatibility data for these games and cannot be undone.");
            deleteDialog.deleteSize = formatter.formatBytes(AppManager.model.selectedCompatSize);
            break;
        case "shader":
            deleteDialog.title = qsTr("Delete shadercache");
            deleteDialog.message = qsTr("Delete the selected shadercache folders? This will remove cached shaders and may cause games to rebuild them on the next launch.");
            deleteDialog.deleteSize = formatter.formatBytes(AppManager.model.selectedShaderSize);
            break;
        }

        deleteDialog.open();
    }
}
