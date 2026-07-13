import QtQuick
import QtQuick.Layouts

Rectangle {
    id: root

    property alias text: folderLabel.text
    property alias sizeText: sizeLabel.text

    signal clicked()

    radius: 8
    implicitWidth: 250
    implicitHeight: 34

    color: hovered
           ? Qt.lighter(palette.base, 1.08)
           : palette.base

    border.width: 1
    border.color: Qt.rgba(1,1,1,0.08)

    property bool hovered: false

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true

        onEntered: root.hovered = true
        onExited: root.hovered = false
        onClicked: root.clicked()
    }

    Behavior on color {
        ColorAnimation {
            duration: 100
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        spacing: 8

        Icon {
            text: "\uf1f8"
            font.pixelSize: 12
            color: "#d9534f"
        }

        Text {
            text: "Delete"
            color: palette.text
            font.pixelSize: 12
            font.bold: true
        }

        Text {
            id: folderLabel
            color: palette.text
            opacity: 0.65
            font.pixelSize: 12
        }

        Item {
            Layout.fillWidth: true
        }

        Text {
            id: sizeLabel
            color: palette.text
            font.pixelSize: 13
            font.bold: true
        }
    }
}
