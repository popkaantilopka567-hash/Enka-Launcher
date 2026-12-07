cmake_minimum_required(VERSION 3.21)
project(EnkaLauncher VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS
    Core Gui Qml Quick QuickControls2 Network Concurrent ShaderTools)

qt_standard_project_setup()

qt_add_executable(EnkaLauncher WIN32
    src/main.cpp
    src/Config.cpp   src/Config.h
    src/Theme.h
    src/Net.h        src/Platform.h
    src/Versions.cpp src/Versions.h
    src/Instances.cpp src/Instances.h
    src/Downloader.cpp src/Downloader.h
    src/JavaManager.cpp src/JavaManager.h
    src/Installer.cpp src/Installer.h
    src/Game.cpp     src/Game.h
    src/Modrinth.cpp src/Modrinth.h
)

# ---- QML module -------------------------------------------------------------
set(QML_SOURCES
    qml/Main.qml
    qml/MeshBackground.qml
    qml/GlassCard.qml
    qml/GButton.qml
    qml/GChip.qml
    qml/GField.qml
    qml/GSlider.qml
    qml/GSwitch.qml
    qml/GDialog.qml
    qml/ActionMenu.qml
    qml/InstanceTile.qml
    qml/InstancesPage.qml
    qml/NewInstanceDialog.qml
    qml/EditInstanceDialog.qml
    qml/ModsPage.qml
    qml/ConsolePage.qml
    qml/ScreenshotsPage.qml
    qml/SettingsPage.qml
)
qt_add_qml_module(EnkaLauncher
    URI EnkaLauncher
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    QML_FILES ${QML_SOURCES}
    RESOURCES
        assets/bg.jpg
        assets/cat.png
        assets/TTRuns-Bold.ttf
        assets/icons/users.png          assets/icons/users-dark.png
        assets/icons/calendar-add.png   assets/icons/calendar-add-dark.png
        assets/icons/camera.png         assets/icons/camera-dark.png
        assets/icons/caret-right.png    assets/icons/caret-right-dark.png
        assets/icons/gear.png           assets/icons/gear-dark.png
        assets/icons/instances.png      assets/icons/instances-dark.png
        assets/icons/mods.png           assets/icons/mods-dark.png
        assets/icons/console.png        assets/icons/console-dark.png
)

# ---- Mesh gradient shader (compiled to .qsb at build time) -------------------
set(MESH_QSB ${CMAKE_CURRENT_BINARY_DIR}/mesh.frag.qsb)
add_custom_command(
    OUTPUT ${MESH_QSB}
    COMMAND Qt6::qsb --glsl "100 es,120,150" --hlsl 50 --msl 12
            -o ${MESH_QSB} ${CMAKE_CURRENT_SOURCE_DIR}/shaders/mesh.frag
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/shaders/mesh.frag
    VERBATIM)
target_sources(EnkaLauncher PRIVATE ${MESH_QSB})
qt_add_resources(EnkaLauncher "shaders"
    PREFIX "/"
    BASE ${CMAKE_CURRENT_BINARY_DIR}
    FILES ${MESH_QSB})

target_link_libraries(EnkaLauncher PRIVATE
    Qt6::Core Qt6::Gui Qt6::GuiPrivate Qt6::Qml Qt6::Quick Qt6::QuickControls2
    Qt6::Network Qt6::Concurrent)

if(MSVC)
    target_compile_options(EnkaLauncher PRIVATE /W3 /utf-8)
else()
    target_compile_options(EnkaLauncher PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# keep the executable out of the QML module directory (build/EnkaLauncher/)
set_target_properties(EnkaLauncher PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# executable icon (Windows)
if(WIN32)
    enable_language(RC)
    target_sources(EnkaLauncher PRIVATE assets/app.rc)
endif()
