import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    height: 48
    anchors.top: parent.top
    anchors.left: parent.left
    anchors.right: parent.right
    color: palette.window

    RowLayout {
        anchors.fill: parent
        anchors.margins: 8

        IconButton {
            id: selectAllButton

            property bool allSelected: AppManager.model.selectedCount === AppManager.model.count

            enabled: !AppManager.scanning
            iconKind: allSelected ? "\uf147" : "\uf0c8"
            ToolTip.text: allSelected ? "Deselect all" : "Select all"
            ToolTip.visible: hovered && enabled

            onClicked: {
                if (!allSelected) {
                    AppManager.model.selectAll();
                } else {
                    AppManager.model.deselectAll();
                }
            }
        }

        ComboBox {
            id: filterBox
            enabled: !AppManager.scanning
            model: ["All", "Has Data", "Steam", "Non-Steam", "Orphan"]
            currentIndex: AppManager.model.filter
            onCurrentIndexChanged: AppManager.model.filter = currentIndex

            Layout.preferredWidth: 110
            Layout.maximumWidth: Layout.preferredWidth
            Layout.minimumWidth: Layout.preferredWidth
        }

        ComboBox {
            id: sortByBox
            enabled: !AppManager.scanning
            model: ["Name", "AppId", "Compat Size", "Shader Size"]
            currentIndex: AppManager.model.sortBy
            onCurrentIndexChanged: AppManager.model.sortBy = currentIndex

            Layout.preferredWidth: 115
            Layout.maximumWidth: Layout.preferredWidth
            Layout.minimumWidth: Layout.preferredWidth
        }

        IconButton {
            iconKind: AppManager.model.sortDescending ? "\uf063" : "\uf062"
            ToolTip.text: AppManager.model.sortDescending ? "Sort descending" : "Sort ascending"
            ToolTip.visible: hovered && enabled
            enabled: !AppManager.scanning
            onClicked: {
                AppManager.model.sortDescending = !AppManager.model.sortDescending;
            }
        }

        Item {
            Layout.fillWidth: true
        }

        IconButton {
            iconKind: "\uf021"
            ToolTip.text: "Rescan Steam libraries"
            ToolTip.visible: hovered && enabled
            enabled: !AppManager.scanning
            onClicked: AppManager.scan()
        }

        IconButton {
            id: hamburgerButton
            iconKind: "\uf0c9"
            enabled: !AppManager.scanning

            property bool ignoreClick: false

            onClicked: {
                if (ignoreClick) {
                    ignoreClick = false;
                    return;
                }

                if (hamburgerMenu.visible) {
                    hamburgerMenu.close();
                } else {
                    hamburgerMenu.popup(hamburgerButton, hamburgerButton.width - hamburgerMenu.width, hamburgerButton.height + 5);
                }
            }

            Menu {
                id: hamburgerMenu

                onClosed: {
                    if (hamburgerButton.pressed) {
                        hamburgerButton.ignoreClick = true;
                    }
                }

                MenuItem {
                    text: "About"

                    onTriggered: {
                        aboutDialog.open();
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: palette.text
        opacity: 0.12
    }
}
