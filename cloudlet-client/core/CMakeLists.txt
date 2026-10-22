find_package(nlohmann_json QUIET)

if(NOT nlohmann_json_FOUND)
    message(WARNING "Please, install nlohmann_json in your system: ")
    message(STATUS "sudo pacman -S nlohmann-json")
    message(FATAL_ERROR "nlohmann-json is required to build this project")
endif()

add_library(cloudlet-client-core gateways/i_server_gateway.hpp
        usecases/confirm_config.cpp
        usecases/confirm_config.hpp
        domain/error/core_error.hpp
        domain/error/core_error_type.hpp
        gateways/i_configuration_gateway.hpp
        gateways/i_local_storage_gateway.hpp
        domain/config.hpp
        gateways/i_logs_gateway.hpp
        domain/file.hpp
        gateways/i_filesystem_gateway.hpp
        infrastructure/storage_controller.cpp
        infrastructure/storage_controller.hpp
        infrastructure/network_controller.cpp
        infrastructure/network_controller.hpp
        infrastructure/logs_controller.cpp
        infrastructure/logs_controller.hpp
        network/domain/socket.cpp
        network/domain/socket.hpp
        gateways/i_logging_gateway.hpp
        usecases/register.cpp
        usecases/register.hpp
        usecases/login.cpp
        usecases/login.hpp)

target_link_libraries(cloudlet-client-core
        PUBLIC
        cloudlet-protocol
        nlohmann_json::nlohmann_json)