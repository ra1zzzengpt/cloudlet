find_package(nlohmann_json QUIET)

if(NOT nlohmann_json_FOUND)
    message(WARNING "Please, install nlohmann_json in your system: ")
    message(STATUS "sudo pacman -S nlohmann-json")
    message(FATAL_ERROR "nlohmann-json is required to build this project")
endif()

find_package(libpqxx QUIET)

if(NOT libpqxx_FOUND)
    message(WARNING "Please, install libpqxx in your system: ")
    message(STATUS "sudo pacman -S libpqxx")
    message(FATAL_ERROR "libpqxx is required to build this project")
endif()

add_executable(cloudlet-server main.cpp)

target_compile_features(cloudlet-server PRIVATE cxx_std_23)

target_link_libraries(cloudlet-server
        PRIVATE
        cloudlet-protocol
        nlohmann_json::nlohmann_json
        libpqxx::pqxx)
