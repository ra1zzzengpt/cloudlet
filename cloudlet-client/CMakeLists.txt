
find_package(Qt6 QUIET COMPONENTS Core Widgets)

if(NOT Qt6_FOUND)
    message(WARNING "Please, install Qt6 in your system: ")
    message(STATUS "sudo pacman -S qt6-base")
    message(FATAL_ERROR "Qt6 Core & Widgets is required to build this project")
endif()

find_package(nlohmann_json QUIET)

if(NOT nlohmann_json_FOUND)
    message(WARNING "Please, install nlohmann_json in your system: ")
    message(STATUS "sudo pacman -S nlohmann-json")
    message(FATAL_ERROR "nlohmann-json is required to build this project")
endif()

add_executable(cloudlet-client main.cpp)

target_compile_features(cloudlet-client PRIVATE cxx_std_23)

target_link_libraries(cloudlet-client
        PRIVATE
        nlohmann_json::nlohmann_json
        cloudlet-protocol
        Qt6::Core
        Qt6::Widgets)
