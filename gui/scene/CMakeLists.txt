# The live wallpaper engine: a QML module, org.nexus.scene, that draws a
# theme folder (docs/SHOWCASE.md, "The theme folder"). Built only when
# asked (-DNEXUS_BUILD_SCENE=ON): it needs Qt 6 with its shader compiler.
#
# The Plasma part, in wallpaper/, is plain files and is not built. It is
# apart so that the test window measures the same engine without Plasma.
find_package(Qt6 6.5 REQUIRED COMPONENTS DBus Gui Qml Quick ShaderTools)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_qml_module(nexus-scene
    URI org.nexus.scene
    VERSION 1.0
    PLUGIN_TARGET nexus-scene
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml/org/nexus/scene"
    SOURCES
        pointer_watch.cpp
        pointer_watch.hpp
        theme_folder.cpp
        theme_folder.hpp
        system_state.cpp
        system_state.hpp
    QML_FILES
        SceneView.qml
)

# Compiled here, into the program. Never read from a theme.
qt_add_shaders(nexus-scene "nexus_scene_shaders"
    PREFIX "/org/nexus/scene"
    FILES scene.frag
)

target_link_libraries(nexus-scene
    PRIVATE
        nexus_system
        Qt6::DBus
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
)
