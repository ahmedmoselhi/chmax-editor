cmake_minimum_required(VERSION 3.16)
# Application version is read from version.txt at the repo root.  Bump that
# file (e.g. 1.0.0 -> 1.0.1) on every software change; the build, installer
# and release workflow all derive the version from it.
file(STRINGS "${CMAKE_SOURCE_DIR}/version.txt" _CHMAX_APP_VERSION LIMIT_COUNT 1)
string(STRIP "${_CHMAX_APP_VERSION}" _CHMAX_APP_VERSION)
if(NOT _CHMAX_APP_VERSION)
    set(_CHMAX_APP_VERSION "0.0.0")
endif()
project(CHMaxEditor VERSION ${_CHMAX_APP_VERSION} LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    QuickControls2
    Qml
    Network
    Widgets
)

find_program(QT_MOC_EXECUTABLE moc)
if(QT_MOC_EXECUTABLE)
    set(CMAKE_MOC_EXECUTABLE ${QT_MOC_EXECUTABLE})
endif()
set(CMAKE_AUTOMOC ON)

add_executable(chmax-editor
    cpp/src/main_qml.cpp
    cpp/src/qmlcontroller.cpp
    cpp/src/model.cpp
    cpp/src/chl.cpp
    cpp/src/json.cpp
    cpp/src/theme_stub.cpp
)

# Windows icon resource (embeds chmax.ico into the .exe so the exe and
# shortcuts show the CHMax icon instead of a generic application icon).
if(WIN32)
    target_sources(chmax-editor PRIVATE cpp/src/chmax.rc)
endif()

target_link_libraries(chmax-editor PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Qml
    Qt6::Network
    Qt6::Widgets
)

install(TARGETS chmax-editor
    RUNTIME DESTINATION bin
)

install(DIRECTORY cpp/qml/
    DESTINATION share/chmax-editor/qml
)

install(FILES
    cpp/assets/chmax.svg
    DESTINATION share/chmax-editor/assets
)

install(FILES
    cpp/assets/chmax.svg
    DESTINATION share/icons/hicolor/scalable/apps
    RENAME chmax.svg
)

install(FILES
    com.github.ahmedmoselhi.CHMaxEditor.desktop
    DESTINATION share/applications
)
