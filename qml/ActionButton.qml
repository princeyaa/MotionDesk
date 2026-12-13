import QtQuick
import QtQuick.Controls

Button {
    id: button
    property bool primary: false
    property bool quiet: false
    property bool selected: false
    property bool danger: false
    implicitWidth: Math.max(38,contentItem.implicitWidth+28)
    implicitHeight: 38
    opacity: enabled ? 1 : 0.48
    font.pixelSize: 14
    font.weight: Font.DemiBold
    contentItem: Text {
        text: button.text
        font: button.font
        elide: Text.ElideRight
        color: button.primary ? "#0b2827" : button.danger ? "#ffb5a6" :
            button.selected ? "#96eedc" : "#e6ecf6"
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: 9
        color: button.primary ? (button.down ? "#62c6b3" : button.hovered ? "#adf8e7" : "#86e6cf")
            : button.selected ? "#224340" : button.down ? "#374355" : button.hovered ? "#303b4d"
            : button.quiet ? "transparent" : "#222c3b"
        border.color: button.visualFocus ? "#bdfff1" : button.selected ? "#47756d" : "transparent"
        border.width: button.visualFocus ? 2 : 1
    }
}
