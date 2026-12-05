find_package(Qt6 QUIET COMPONENTS Core Widgets)

if(NOT Qt6_FOUND)
    message(WARNING "Please, install Qt6 in your system: ")
    message(STATUS "sudo pacman -S qt6-base")
    message(FATAL_ERROR "Qt6 Core & Widgets is required to build this project")
endif()

set(CMAKE_AUTOMOC ON)

add_executable(cloudlet-qt-client main.cpp
        ui/composite-widgets/main_window.cpp
        ui/composite-widgets/main_window.hpp
        ui/composite-widgets/server_widget.cpp
        ui/composite-widgets/server_widget.hpp
        ui/composite-widgets/entry_widget.cpp
        ui/composite-widgets/entry_widget.hpp
        ui/composite-widgets/main_widget.cpp
        ui/composite-widgets/main_widget.hpp
        ui/composite-widgets/file_widget.cpp
        ui/composite-widgets/file_widget.hpp
        ui/dialogs/file_dialog.cpp
        ui/dialogs/file_dialog.hpp
        ui/widgets/progress_widget.cpp
        ui/widgets/progress_widget.hpp
        ui/widgets/loading_state_widget.cpp
        ui/widgets/loading_state_widget.hpp
        ui/dialogs/account_dialog.cpp
        ui/dialogs/account_dialog.hpp
)

target_compile_features(cloudlet-qt-client PRIVATE cxx_std_23)

target_link_libraries(cloudlet-qt-client
        PRIVATE
        cloudlet-client-core
        Qt6::Core
        Qt6::Widgets)

target_include_directories(cloudlet-qt-client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})