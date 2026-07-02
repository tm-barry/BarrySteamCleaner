import QtQuick
import QtQuick.Controls

Button {
    id: control

    property string iconKind: ""
    property int iconSize: 16

    FontLoader {
        id: fontAwesome
        source: "qrc:/assets/fonts/fa-6-solid-900.otf"
    }

    contentItem: Text {
        text: control.iconKind
        font.family: fontAwesome.name
        font.pixelSize: control.iconSize
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: control.enabled
                       ? control.palette.buttonText
                       : control.palette.mid
    }
}