import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: aboutDialog
    modal: true
    standardButtons: Dialog.Ok
    implicitWidth: 400
    implicitHeight: 400
    anchors.centerIn: Overlay.overlay

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        Image {
            source: "qrc:/assets/icons/barrysteamcleaner.svg"

            width: 128
            height: 128

            sourceSize.width: width
            sourceSize.height: height

            fillMode: Image.PreserveAspectFit
            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: AppName
            font.pixelSize: 24
            font.bold: true

            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: AppVersion
            font.pixelSize: 16
            font.bold: true
            opacity: 0.6

            Layout.alignment: Qt.AlignHCenter
        }

        Label {
            text: qsTr("BarrySteamCleaner is a lightweight Qt app that helps you manage and clean up Steam's shadercache and compatdata directories to reclaim disk space.")

            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter

            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
        }
    }
}
