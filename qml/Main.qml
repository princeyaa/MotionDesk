import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtMultimedia

Rectangle {
    id: root
    width: 1040
    height: 720
    color: "#10151e"
    property var library: desk.library
    property var screens: desk.displays
    property int displayIndex: 0
    property var monitor: screens[displayIndex] || ({pixels:Qt.size(1,1),canvas:Qt.size(1,1)})
    property int mode: screens.length > 1 ? desk.layout : 0
    property bool fit: false
    property var choice: library[0]
    property bool playing: true
    property bool compact: width < 920 || height < 670
    property int pad: compact ? 20 : 32
    readonly property bool ready: scene.ready && (choice.kind !== 2 || player.hasVideo)
    readonly property bool motion: choice.kind !== 1 || choice.snow
    readonly property size target: mode === 2 ? monitor.canvas : monitor.pixels
    readonly property string subtext: scene.failed || player.error !== MediaPlayer.NoError
        ? "Cannot open this file. Check its location or format."
        : scene.factor > 1.05 ? "Enlarged " + scene.factor.toFixed(1) + "× · Detail may soften"
        : fit ? "Entire frame · May show borders" : "Fills the screen · Edges may crop"
    function selectItem(item) {
        choice = item
        playing = true
        desk.dismiss()
    }
    function loadDisplay() {
        let saved = desk.selected(displayIndex)
        if (saved.url) {
            choice = saved
            fit = saved.fit
        }
    }
    Component.onCompleted: loadDisplay()
    Connections {
        target: desk
        function onDisplaysChanged() {
            root.displayIndex = 0
            if (root.screens.length < 2) root.mode = 0
            root.loadDisplay()
        }
        function onLibraryChanged() {
            root.choice = desk.library[0]
            root.playing = true
            gallery.positionViewAtBeginning()
        }
        function onStateChanged() {
            if (desk.active) feedback.restart()
        }
    }
    Timer { id: feedback; interval: 2200 }
    FileDialog {
        id: picker
        title: "Add wallpapers"
        fileMode: FileDialog.OpenFiles
        nameFilters: ["Wallpapers (*.png *.jpg *.jpeg *.webp *.bmp *.gif *.mp4 *.m4v *.mov *.mkv *.webm *.avi)", "All files (*)"]
        onAccepted: desk.importFiles(selectedFiles)
    }
    MediaPlayer {
        id: player
        source: root.choice.kind === 2 ? root.choice.url : ""
        videoOutput: scene.video
        loops: MediaPlayer.Infinite
        onSourceChanged: if (source.toString() !== "") play()
        onErrorOccurred: (error,description) => console.warn(description)
    }
    onPlayingChanged: if (choice.kind === 2) { if (playing) player.play(); else player.pause() }
    component Caption: Text {
        color: "#a4b2c6"
        font.pixelSize: 13
        elide: Text.ElideRight
    }
    component Heading: Text {
        color: "#f4f7fc"
        font.pixelSize: 15
        font.weight: Font.DemiBold
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.pad
        anchors.topMargin: root.compact ? 12 : 21
        anchors.bottomMargin: root.compact ? 14 : 24
        spacing: root.compact ? 14 : 22
        RowLayout {
            Layout.fillWidth: true
            spacing: 11
            Image { source: "../assets/mark.svg"; sourceSize: Qt.size(76,76); Layout.preferredWidth: 38; Layout.preferredHeight: 38 }
            Heading { text: "MotionDesk"; font.pixelSize: 23; font.letterSpacing: -0.7 }
            Item { Layout.fillWidth: true }
            ActionButton {
                visible: desk.active
                quiet: true
                text: desk.manual ? "Resume" : desk.paused ? "Auto-paused" : "Pause motion"
                onClicked: desk.manual = !desk.manual
            }
            ActionButton {
                text: "Settings"
                quiet: true
                onClicked: settings.open()
            }
            ActionButton {
                text: "+   Add media"
                onClicked: picker.open()
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: root.pad
            ColumnLayout {
                Layout.fillHeight: true
                Layout.fillWidth: true
                spacing: root.compact ? 8 : 13
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "#0b0f17"
                    radius: 10
                    Scene {
                        id: scene
                        anchors.centerIn: parent
                        width: Math.min(parent.width,parent.height*target.width/target.height)
                        height: Math.min(parent.height,parent.width*target.height/target.width)
                        preview: true
                        itemData: root.choice
                        fit: root.fit
                        target: root.target
                        running: root.playing
                    }
                    Caption {
                        anchors.centerIn: parent
                        visible: !root.ready
                        text: scene.failed || player.error !== MediaPlayer.NoError ? "Media unavailable" : "Loading preview…"
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    Heading {
                        Layout.fillWidth: true
                        font.pixelSize: 20
                        text: root.choice.title
                        elide: Text.ElideMiddle
                    }
                    Caption {
                        visible: scene.resolution.width > 0
                        text: scene.resolution.width + " × " + scene.resolution.height
                    }
                    ActionButton {
                        visible: root.motion
                        text: root.playing ? "Ⅱ" : "▶"
                        height: 32
                        Accessible.name: root.playing ? "Pause preview" : "Play preview"
                        onClicked: root.playing = !root.playing
                    }
                }
            }
            ColumnLayout {
                Layout.preferredWidth: root.compact ? 236 : 270
                Layout.maximumWidth: root.compact ? 236 : 270
                Layout.fillHeight: true
                spacing: root.compact ? 7 : 10
                Heading { text: "Display" }
                Picker {
                    Layout.fillWidth: true
                    model: root.screens
                    textRole: "title"
                    currentIndex: root.displayIndex
                    enabled: root.mode === 0 && count > 1
                    displayText: root.mode === 0 ? currentText : "All displays"
                    onActivated: index => { root.displayIndex = index; root.loadDisplay() }
                }
                Caption {
                    Layout.fillWidth: true
                    text: root.mode === 1 ? "One playback clock across displays"
                        : root.target.width + " × " + root.target.height +
                          (root.mode === 2 ? "   ·   Panorama" : "   ·   "+root.monitor.refresh+" Hz")
                }
                Picker {
                    visible: root.screens.length > 1
                    model: ["Independent", "Synchronize", "Span across displays"]
                    Layout.fillWidth: true
                    currentIndex: root.mode
                    onActivated: index => root.mode = index
                }
                Item { Layout.fillHeight: true; Layout.maximumHeight: 14 }
                Heading { text: "Framing" }
                RowLayout {
                    spacing: 6
                    Layout.fillWidth: true
                    ActionButton {
                        Layout.fillWidth: true
                        text: "Fill"
                        selected: !root.fit
                        onClicked: root.fit = false
                    }
                    ActionButton {
                        Layout.fillWidth: true
                        text: "Fit"
                        selected: root.fit
                        onClicked: root.fit = true
                    }
                }
                Caption {
                    Layout.fillWidth: true
                    text: root.subtext
                    font.pixelSize: 12
                    color: scene.factor > 1.05 || scene.failed ? "#ffc69a" : "#a4b2c6"
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                }
                Item { Layout.fillHeight: true }
                ActionButton {
                    Layout.fillWidth: true
                    implicitHeight: root.compact ? 42 : 48
                    primary: true
                    enabled: root.ready
                    text: feedback.running && desk.active ? "✓   Wallpaper applied" : "Apply wallpaper"
                    onClicked: {
                        desk.apply(root.choice.url, root.displayIndex,root.mode,root.fit)
                        if (desk.active && root.motion) root.playing = false
                    }
                }
            }
        }
        ColumnLayout {
            spacing: 12
            Layout.fillWidth: true
            RowLayout {
                Layout.fillWidth: true
                Heading { text: "Library"; font.pixelSize: 19 }
                Item { Layout.fillWidth: true }
                ActionButton {
                    visible: !root.choice.builtin
                    quiet: true
                    implicitHeight: 28
                    text: "Remove from library"
                    onClicked: desk.removeFile(root.choice.url)
                }
                ActionButton {
                    visible: gallery.count > 4
                    text: "‹"
                    implicitHeight: 28
                    enabled: !gallery.atXBeginning
                    onClicked: gallery.contentX = Math.max(gallery.originX, gallery.contentX-gallery.step)
                }
                ActionButton {
                    visible: gallery.count > 4
                    text: "›"
                    implicitHeight: 28
                    enabled: !gallery.atXEnd
                    onClicked: gallery.contentX = Math.min(gallery.originX+gallery.contentWidth-gallery.width, gallery.contentX+gallery.step)
                }
            }
            ListView {
                id: gallery
                Layout.fillWidth: true
                Layout.preferredHeight: root.compact ? 122 : 158
                property real step: (width+spacing)/4
                orientation: ListView.Horizontal
                model: root.library
                spacing: root.compact ? 12 : 18
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                delegate: AbstractButton {
                    id: tile
                    required property var modelData
                    width: gallery.step-gallery.spacing
                    height: gallery.height
                    checked: modelData.url.toString() === root.choice.url.toString()
                    onClicked: root.selectItem(modelData)
                    Accessible.name: modelData.title
                    background: Item {}
                    contentItem: Column {
                        spacing: 7
                        Rectangle {
                            width: parent.width
                            height: parent.height-27
                            radius: 7
                            color: "#1d2a3c"
                            border.width: 2
                            border.color: tile.checked || tile.visualFocus ? "#86e6cf" : tile.hovered ? "#889ab2" : "transparent"
                            Image {
                                id: tileImage
                                anchors.fill: parent
                                anchors.margins: 5
                                fillMode: Image.PreserveAspectCrop
                                clip: true
                                sourceSize.width: 512
                                autoTransform: true
                                asynchronous: true
                                source: tile.modelData.kind === 2 ? "" : tile.modelData.url
                            }
                            Heading {
                                anchors.centerIn: parent
                                text: tile.modelData.kind === 2 ? "▶  Video" : tileImage.status === Image.Error ? "Missing file" : ""
                            }
                            Rectangle {
                                visible: tile.modelData.snow || tile.modelData.kind === 3
                                x: 12; y: 12
                                color: "#bc0b1321"
                                radius: 5
                                width: 48; height: 23
                                Heading {
                                    anchors.centerIn: parent
                                    text: tile.modelData.snow ? "Live" : "GIF"
                                    font.pixelSize: 12
                                }
                            }
                        }
                        Heading {
                            width: parent.width
                            leftPadding: 4
                            font.pixelSize: 14
                            color: tile.checked ? "#86e6cf" : "#d6dfed"
                            text: tile.modelData.title
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
    Popup {
        id: settings
        modal: true
        focus: true
        anchors.centerIn: parent
        padding: 26
        width: 430
        background: Rectangle { radius: 16; color: "#17212f"; border.color: "#36455a" }
        contentItem: ColumnLayout {
            spacing: 12
            Heading { text: "Settings"; font.pixelSize: 21 }
            CheckBox {
                text: "Start at sign-in after applying a wallpaper"
                palette.text: "#e6ecf6"
                checked: desk.login
                onToggled: desk.login = checked
            }
            CheckBox {
                text: "Pause motion on battery power"
                palette.text: "#e6ecf6"
                checked: desk.battery
                onToggled: desk.battery = checked
            }
            CheckBox {
                text: Qt.platform.os === "osx" ? "Pause when hidden" : "Pause for full-screen apps"
                palette.text: "#e6ecf6"
                checked: desk.fullscreen
                onToggled: desk.fullscreen = checked
            }
            Caption {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: desk.trayAvailable ? "Close this window to keep your wallpaper running in the system tray." : "No system tray detected. Keep this window open to run your wallpaper."
            }
            RowLayout {
                ActionButton {
                    enabled: desk.active
                    danger: true
                    text: "Restore original desktop"
                    onClicked: { desk.clear(); settings.close() }
                }
                Item { Layout.fillWidth: true }
                ActionButton { text: "Done"; primary: true; onClicked: settings.close() }
            }
        }
    }
    Rectangle {
        visible: desk.message.length > 0
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 18
        width: Math.min(parent.width-40,620)
        height: errorText.implicitHeight+32
        radius: 10
        color: "#542d35"
        Heading {
            id: errorText
            anchors.verticalCenter: parent.verticalCenter
            x: 18; width: parent.width-72
            wrapMode: Text.WordWrap
            text: desk.message
        }
        ActionButton {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: "×"
            quiet: true
            onClicked: desk.dismiss()
        }
    }
    DropArea {
        anchors.fill: parent
        onDropped: drop => { if (drop.hasUrls) desk.importFiles(drop.urls) }
        Rectangle {
            anchors.fill: parent
            visible: parent.containsDrag
            color: "#d910151e"
            border.width: 3
            border.color: "#86e6cf"
            Heading { anchors.centerIn: parent; text: "Drop to add to your library"; font.pixelSize: 25 }
        }
    }
    Shortcut { sequence: StandardKey.Open; onActivated: picker.open() }
    Shortcut { sequence: StandardKey.Quit; onActivated: Qt.quit() }
}
