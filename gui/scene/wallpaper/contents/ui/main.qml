import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid
import org.kde.taskmanager as TaskManager
import org.nexus.scene as Nexus

// The scene as a Plasma wallpaper: says when it may move, and draws
// nothing itself.
WallpaperItem {
    id: root

    // Windows on this screen, desktop and activity that hide the
    // wallpaper: maximised or full-screen, and not minimised.
    property int covering: 0

    Nexus.SystemState { id: system }

    Nexus.SceneView {
        id: view
        objectName: "nexusScene"
        anchors.fill: parent
        theme: root.configuration.Theme
        level: root.configuration.Level
        // Kirigami gives 0 or 1 ms when animation speed is "Instant",
        // which is how KDE says reduced motion.
        paused: !system.onMains || system.locked || root.covering > 0
                || Kirigami.Units.longDuration <= 1
        pointerX: mouse.inside && width > 0 ? mouse.position.x / width * 2 - 1 : 0
        pointerY: mouse.inside && height > 0 ? mouse.position.y / height * 2 - 1 : 0
    }

    // Not a HoverHandler: the desktop's icon layer takes the hover, and
    // no handler here or above is told (0.2.45, pointer_watch.hpp).
    Nexus.PointerWatch {
        id: mouse
        item: root
    }

    TaskManager.VirtualDesktopInfo { id: desktops }
    TaskManager.ActivityInfo { id: activities }

    TaskManager.TasksModel {
        id: windows
        groupMode: TaskManager.TasksModel.GroupDisabled
        sortMode: TaskManager.TasksModel.SortDisabled
        filterByScreen: true
        screenGeometry: Qt.rect(root.Screen.virtualX, root.Screen.virtualY,
                                root.Screen.width, root.Screen.height)
        filterByVirtualDesktop: true
        virtualDesktop: desktops.currentDesktop
        filterByActivity: true
        activity: activities.currentActivity
    }

    Instantiator {
        model: windows
        delegate: QtObject {
            readonly property bool covers: model.IsWindow === true
                && model.IsMinimized !== true
                && (model.IsMaximized === true || model.IsFullScreen === true)
            property bool counted: false
            function count() {
                if (covers !== counted) {
                    counted = covers;
                    root.covering += covers ? 1 : -1;
                }
            }
            onCoversChanged: count()
            Component.onCompleted: count()
            Component.onDestruction: if (counted) root.covering -= 1
        }
    }
}
