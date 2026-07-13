import QtQuick
import QtQuick.Controls

Button {
    id: control

    property string iconKind: ""
    property int iconSize: 16

    contentItem: Icon {
        iconKind: control.iconKind
        iconSize: control.iconSize

        color: control.enabled
               ? control.palette.buttonText
               : control.palette.mid
    }
}