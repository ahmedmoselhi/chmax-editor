cmake_minimum_required(VERSION 3.16)
project(CHMaxEditor VERSION 1.0.0 LANGUAGES CXX)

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
    chmax-editor.desktop
    DESTINATION share/applications
)
