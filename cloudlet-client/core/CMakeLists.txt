find_package(nlohmann_json QUIET)

if(NOT nlohmann_json_FOUND)
    message(WARNING "Please, install nlohmann_json in your system: ")
    message(STATUS "sudo pacman -S nlohmann-json")
    message(FATAL_ERROR "nlohmann-json is required to build this project")
endif()

add_library(cloudlet-client-core
        usecases/confirm_config.cpp
        usecases/confirm_config.hpp
        domain/error/core_error.hpp
        domain/error/core_error_type.hpp
        gateways/i_configuration_gateway.hpp
        gateways/i_local_storage_gateway.hpp
        domain/config.hpp
        gateways/i_logs_gateway.hpp
        domain/file_info.hpp
        gateways/i_filesystem_gateway.hpp
        infrastructure/storage_controller.cpp
        infrastructure/storage_controller.hpp
        infrastructure/io_network_module.cpp
        infrastructure/io_network_module.hpp
        infrastructure/logs_controller.cpp
        infrastructure/logs_controller.hpp
        network/domain/socket.cpp
        network/domain/socket.hpp
        gateways/i_auth_gateway.hpp
        usecases/register.cpp
        usecases/register.hpp
        usecases/login.cpp
        usecases/login.hpp
        gateways/i_packages_queue_gateway.hpp
        infrastructure/packages_queue.cpp
        infrastructure/packages_queue.hpp
        network/domain/connection.cpp
        network/domain/connection.hpp
        gateways/i_connection_gateway.hpp
        gateways/i_recv_gateway.hpp
        gateways/i_package_tracer.hpp
        infrastructure/package_tracer.cpp
        infrastructure/package_tracer.hpp
        network/domain/send.hpp
        usecases/send_file.cpp
        usecases/send_file.hpp
        usecases/load_file.cpp
        usecases/load_file.hpp
        utils/unit_scaling.cpp
        utils/unit_scaling.hpp
        parsers/response_parser.cpp
        parsers/response_parser.hpp
        infrastructure/auth_module.cpp
        infrastructure/auth_module.hpp
        gateways/i_io_network_gateway.hpp
        network/domain/downloading_file_info.cpp
        network/domain/downloading_file_info.hpp
)

target_link_libraries(cloudlet-client-core
        PUBLIC
        cloudlet-protocol
        nlohmann_json::nlohmann_json)

if (BUILD_TESTING)
    include(CTest)
    add_subdirectory(tests)
endif ()