find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

qt_add_resources(HARMONIA_QML_RESOURCES
    qml/harmonia_qml.qrc
)

add_library(harmonia_ui_core STATIC
    include/harmonia/ui/preset_list_model.hpp
    include/harmonia/ui/harmonia_controller.hpp
    src/preset_list_model.cpp
    src/harmonia_controller.cpp
    ${HARMONIA_QML_RESOURCES}
)

add_library(harmonia::ui_core ALIAS harmonia_ui_core)

target_include_directories(harmonia_ui_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(harmonia_ui_core
    PUBLIC
        harmonia::audio
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)

harmonia_set_warnings(harmonia_ui_core)

if(HARMONIA_ENABLE_SANITIZERS)
    harmonia_enable_sanitizers(harmonia_ui_core)
endif()

add_executable(harmonia_ui
    src/main.cpp
)

target_link_libraries(harmonia_ui
    PRIVATE
        harmonia::ui_core
)

harmonia_set_warnings(harmonia_ui)

if(HARMONIA_ENABLE_SANITIZERS)
    harmonia_enable_sanitizers(harmonia_ui)
endif()