# One file per command area (0.1.96): main.cpp reads the command line,
# cli.hpp declares what the files share.
add_executable(nexus
    src/main.cpp
    src/common.cpp
    src/inspect.cpp
    src/profile.cpp
    src/install.cpp
    src/remove.cpp
    src/source.cpp
    src/container.cpp
    src/setup.cpp
    src/app.cpp
    src/language.cpp
    src/summary.cpp
    src/doctor.cpp
    src/history.cpp
    src/update.cpp
    src/rollback.cpp
    src/security.cpp
    src/server.cpp
    src/dualboot.cpp
    src/gaming.cpp
    src/gamecheck.cpp
    src/cyber.cpp
    src/dev.cpp
    src/vpn.cpp
    src/specs.cpp
    src/guide.cpp
)

target_link_libraries(nexus
    PRIVATE
        nexus_core
        nexus_system
        nexus_hardware
)

# `nexus specs` shows the same logo as fastfetch, copied in at build
# time from its one source (0.2.26: specs drew its own copy by hand, and
# that copy leaned and had a doubled diagonal; seen on the Acer). Editing the file re-runs cmake.
set(NEXUS_LOGO_SOURCE "${PROJECT_SOURCE_DIR}/image/fastfetch/nexus-logo.txt")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${NEXUS_LOGO_SOURCE}")
file(READ "${NEXUS_LOGO_SOURCE}" NEXUS_LOGO_TEXT)
configure_file("${PROJECT_SOURCE_DIR}/cmake/nexus_logo.h.in"
               "${NEXUS_VERSION_DIR}/nexus_logo.h" @ONLY)
