import QtQuick
import QtQuick.Controls

Text {
    property string iconKind: ""
    property int iconSize: 16

    FontLoader {
        id: fontAwesome
        source: "qrc:/assets/fonts/fa-6-solid-900.otf"
    }

    text: iconKind
    font.family: fontAwesome.name
    font.pixelSize: iconSize
    horizontalAlignment: Text.AlignHCenter
    verticalAlignment: Text.AlignVCenter
    color: palette.text
}