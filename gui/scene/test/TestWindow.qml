// The engine in an ordinary window, without Plasma. For measuring and
// for looking at a theme; not installed.
//
//   qml TestWindow.qml -- LEVEL [THEMES-FOLDER [THEME [PIXELS-WIDE [MILLISECONDS]]]]
//
// LEVEL is still, balanced, full, ultra, or picture (no engine: the starting
// point). PIXELS-WIDE draws as many points as a screen that wide would,
// inside this small window. MILLISECONDS is the time between frames.
import QtQuick
import org.nexus.scene

Window {
    id: window
    width: 960
    height: 600
    visible: true
    title: "Nexus scene test"
    color: "#0b0d0f"

    readonly property var words: {
        const all = Qt.application.arguments;
        return all.slice(all.indexOf("--") + 1);
    }
    readonly property string mode: words[0] ?? "balanced"
    readonly property int screenPixels: Number(words[3] ?? 0)

    ThemeFolder {
        id: folder
        root: window.words[1] || "/usr/share/nexus/themes"
        wanted: window.words[2] ?? ""
    }

    Image {
        anchors.fill: parent
        visible: window.mode === "picture"
        source: visible ? folder.scene : ""
        fillMode: Image.PreserveAspectCrop
    }

    Loader {
        anchors.fill: parent
        active: window.mode !== "picture"
        sourceComponent: SceneView {
            id: view
            themesRoot: folder.root
            theme: folder.wanted
            level: ["still", "balanced", "full", "ultra"].indexOf(window.mode)
            Component.onCompleted: {
                if (window.screenPixels > 0)
                    screenPixels = window.screenPixels;
                if (window.words[4])
                    frameTime = Number(window.words[4]);
            }
            Timer {
                interval: 1000
                running: true
                repeat: true
                property int before: 0
                onTriggered: {
                    console.warn("frames", view.frames - before, "theme", view.usedTheme,
                                "ready", view.ready, "window", view.width * Screen.devicePixelRatio
                                + "x" + view.height * Screen.devicePixelRatio, "drawn wide", view.drawnWidth);
                    before = view.frames;
                }
            }
        }
    }
}
