import QtQuick

// Draws one theme folder. Knows nothing about Plasma: the wallpaper and
// the test window both use this file, so what is measured is what ships.
Item {
    id: root

    property alias themesRoot: folder.root
    property alias theme: folder.wanted
    readonly property alias usedTheme: folder.used
    readonly property alias problem: folder.problem

    // 3 Ultra, 2 Full, 1 Balanced, 0 Still
    property int level: 1
    // Set by whoever knows about batteries and windows. The last picture
    // stays; nothing is redrawn.
    property bool paused: false
    // The mouse, -1 to 1 from the middle, or 0,0 when it is not known.
    property real pointerX: 0
    property real pointerY: 0

    // The screen's width in points, and how many of them are really drawn:
    // a part of them, and on a very fine screen never more than a limit
    // (0.2.38: on Iris Xe, 1760 drawn points across kept the graphics
    // chip busy about twice as long as 1056).
    property real screenPixels: width * Screen.devicePixelRatio
    readonly property int drawnWidth: Math.max(1, Math.round(
        level >= 2 ? Math.min(screenPixels * 0.8, 2560)
        : level === 1 ? Math.min(screenPixels * 0.55, 1440)
        : screenPixels))
    // 60, 30 and 20 pictures a second. Slow fog does not need more than
    // 20, and every picture also costs the program that shows the windows:
    // at 60 the processor of an Iris Xe laptop took about 3.9 W more.
    property int frameTime: level >= 3 ? 16 : level === 2 ? 33 : 50

    readonly property bool ready: folder.used !== ""
        && scenePicture.status === Image.Ready
        && depthPicture.status === Image.Ready
    // Without a graphics chip there is no shader: show the plain picture.
    readonly property bool canDraw: ready
        && GraphicsInfo.api !== GraphicsInfo.Software
        && effect.status !== ShaderEffect.Error
    readonly property bool moving: canDraw && visible && !paused && level > 0
    // Counted for the tests and for measuring.
    property int frames: 0

    ThemeFolder { id: folder }

    // Behind everything: what is left when no theme works at all.
    Rectangle {
        anchors.fill: parent
        color: "#0b0d0f"
    }

    Image {
        id: scenePicture
        anchors.fill: parent
        source: folder.scene
        asynchronous: true
        fillMode: Image.PreserveAspectCrop
        visible: root.ready && !root.canDraw
        onStatusChanged: if (status === Image.Error) folder.pictureFailed()
    }

    Image {
        id: depthPicture
        source: folder.depth
        asynchronous: true
        visible: false
        onStatusChanged: if (status === Image.Error) folder.pictureFailed()
    }

    ShaderEffect {
        id: effect
        anchors.fill: parent
        visible: root.canDraw
        blending: false
        fragmentShader: "qrc:/org/nexus/scene/scene.frag.qsb"

        // Drawn smaller and stretched: the fog hides it, and the cost
        // goes with the number of points.
        layer.enabled: root.drawnWidth !== Math.round(width * Screen.devicePixelRatio)
        layer.smooth: true
        layer.textureSize: Qt.size(root.drawnWidth, Math.max(1,
            Math.round(root.drawnWidth / Math.max(0.01, screenAspect))))

        readonly property var values: folder.values
        readonly property real screenAspect: height > 0 ? width / height : 1

        property variant scenePicture: scenePicture
        property variant depthPicture: depthPicture

        property real uTime: 12
        property real uLid: 1
        property real uAspect: values.aspect ?? 1.7778
        property real uRadius: values.radius ?? 0.1
        property real uFog: values.fog ?? 0
        property real uRain: values.rain ?? 0
        property real uBeam: values.beam ?? 0
        property real uFlicker: values.flicker ?? 0
        property real uRipple: values.ripple ?? 0
        property real uDrones: values.drones ?? 0
        property real uSparks: values.sparks ?? 0
        property vector2d uCrop: Qt.vector2d(
            Math.min(1, screenAspect / uAspect),
            Math.min(1, uAspect / screenAspect))
        property vector2d uLean: Qt.vector2d(0, 0)
        property vector2d uEye: values.eye ?? Qt.vector2d(0.5, 0.5)
        property vector2d uLook: Qt.vector2d(0, 0)
        property color uGlowColour: values.glow ?? "black"
        property color uBeamColour: values.beamColour ?? "black"
        property color uSparkColour: values.sparkColour ?? "black"
        property color uFogColour: values.fogColour ?? "black"
        property color uFogEyeColour: values.fogEyeColour ?? "black"
        property color uRainColour: values.rainColour ?? "black"
        property color uDroneColour1: values.droneColour1 ?? "black"
        property color uDroneColour2: values.droneColour2 ?? "black"
        property vector3d uLampAxis: values.lampAxis ?? Qt.vector3d(0, 0, 0)
    }

    // A timer, not an animation: an animation redraws at the screen's own
    // rate, 120 times a second on the Acer.
    Timer {
        id: clock
        interval: root.frameTime
        repeat: true
        running: root.moving

        property real last: 0
        property real leanX: 0
        property real leanY: 0
        property real untilBlink: 6

        onRunningChanged: last = 0
        onTriggered: {
            const now = Date.now();
            // After a pause, or when the computer was busy, go on from
            // the same place instead of jumping.
            const step = last > 0 ? Math.max(0, Math.min(0.1, (now - last) / 1000)) : 0;
            last = now;

            // Large times lose precision on the graphics chip, and the
            // rain would stutter; every four hours it starts again.
            let time = effect.uTime + step;
            if (time > 14400)
                time = 12;

            untilBlink -= step;
            let lid = effect.uLid + (1 - effect.uLid) * (1 - Math.exp(-step * 7));
            if (untilBlink < 0) {
                untilBlink = 5 + Math.random() * 9;
                lid = 0.02;
            }

            const follow = 1 - Math.exp(-step * 4.5);
            leanX += (root.pointerX + 0.22 * Math.sin(time * 0.13) - leanX) * follow;
            leanY += (root.pointerY + 0.16 * Math.sin(time * 0.17 + 1) - leanY) * follow;
            const lookX = leanX - (effect.uEye.x * 2 - 1);
            const lookY = leanY - (effect.uEye.y * 2 - 1);
            const reach = Math.hypot(lookX, lookY) || 1;
            const pull = Math.min(1, reach * 1.4) / reach;

            effect.uTime = time;
            effect.uLid = lid;
            effect.uLean = Qt.vector2d(-leanX, -leanY);
            effect.uLook = Qt.vector2d(lookX * pull, lookY * pull);
            root.frames += 1;
        }
    }
}
