import QtQuick
import QtQuick.Controls

ComboBox {
    id: combo
    implicitHeight: 42
    leftPadding: 13
    rightPadding: 32
    font.pixelSize: 14
    palette.window: "#222c3b"
    palette.text: "#eef3fa"
    palette.buttonText: "#eef3fa"
    palette.highlight: "#30554f"
    palette.highlightedText: "#ffffff"
    background: Rectangle {
        radius: 8
        color: "#1c2532"
        border.color: combo.visualFocus ? "#86e6cf" : combo.hovered ? "#57687d" : "#344155"
    }
    contentItem: Text {
        text: combo.displayText
        color: "#f4f7fc"
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        font: combo.font
    }
    indicator: Text {
        x: parent.width-26
        anchors.verticalCenter: parent.verticalCenter
        text: "⌄"
        bottomPadding: 5
        color: "#c4d2e7"
        font.pixelSize: 18
    }
    delegate: ItemDelegate {
        required property int index
        width: combo.width
        highlighted: combo.highlightedIndex === index
        background: Rectangle { color: parent.highlighted ? "#30554f" : "#222c3b" }
        contentItem: Text { text: combo.textAt(index); color: "#f4f7fc"; elide: Text.ElideRight }
    }
}
