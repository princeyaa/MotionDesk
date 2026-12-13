import QtQuick
import QtMultimedia

Rectangle {
    id: scene
    color: "#080b11"
    clip: true
    property var itemData: ({})
    property size target: Qt.size(1920,1080)
    property rect viewport: Qt.rect(0,0,1,1)
    property bool fit: false
    property bool running: true
    property bool preview: false
    property alias sink: video.videoSink
    property alias video: video
    readonly property bool ready: itemData.kind === 1 ? still.status === Image.Ready :
        itemData.kind === 3 && preview ? gif.status === Image.Ready : video.sourceRect.width > 0
    readonly property bool failed: still.status === Image.Error || gif.status === Image.Error
    readonly property size resolution: itemData.kind === 2
        ? Qt.size(video.sourceRect.width,video.sourceRect.height) : (itemData.pixels || Qt.size(0,0))
    readonly property real factor: {
        if (resolution.width < 1 || resolution.height < 1) return 0
        let a = target.width/resolution.width, b = target.height/resolution.height
        return fit ? Math.min(a,b) : Math.max(a,b)
    }

    Item {
        id: plane
        width: scene.width / scene.viewport.width
        height: scene.height / scene.viewport.height
        x: -scene.viewport.x * width
        y: -scene.viewport.y * height
        Image {
            id: still
            anchors.fill: parent
            fillMode: scene.fit ? Image.PreserveAspectFit : Image.PreserveAspectCrop
            autoTransform: true
            asynchronous: true
            cache: false
            smooth: true
            mipmap: !scene.preview && scene.factor < 0.7
            sourceSize.width: scene.preview ? Math.min(2048, Math.ceil(plane.width*Screen.devicePixelRatio*1.4))
                : Math.min(8192, Math.ceil(scene.resolution.width * Math.min(1,scene.factor || 1)))
            source: scene.itemData.kind === 1 ? scene.itemData.url : ""
        }
        AnimatedImage {
            id: gif
            anchors.fill: parent
            fillMode: still.fillMode
            cache: false
            playing: visible
            paused: !scene.running
            asynchronous: true
            visible: scene.preview && scene.itemData.kind === 3
            source: visible ? scene.itemData.url : ""
        }
        VideoOutput {
            id: video
            anchors.fill: parent
            visible: scene.itemData.kind === 2 || (!scene.preview && scene.itemData.kind === 3)
            fillMode: scene.fit ? VideoOutput.PreserveAspectFit : VideoOutput.PreserveAspectCrop
            endOfStreamPolicy: VideoOutput.KeepLastFrame
        }
        Item {
            anchors.fill: parent
            visible: scene.itemData.snow === true
            property real phase: 0
            Timer {
                interval: 42
                running: parent.visible && scene.running
                repeat: true
                onTriggered: parent.phase = (parent.phase + interval/1000) % 600
            }
            Repeater {
                model: parent.visible ? 64 : 0
                Rectangle {
                    required property int index
                    radius: width/2
                    width: Math.max(1.4, (1+index%3)*plane.height/850)
                    height: width
                    color: "#e3f9ff"
                    opacity: 0.25 + (index%5)*0.13
                    x: plane.width * ((index*0.61803)%1 + Math.sin(parent.phase*0.45 + index)*0.026)
                    y: plane.height * ((index*0.433 + parent.phase*(1+index%3)/30)%1)
                }
            }
        }
    }
}
