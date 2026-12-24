find_package(nlohmann_json QUIET)

if(NOT nlohmann_json_FOUND)
    message(WARNING "Please, install nlohmann_json in your system: ")
    message(STATUS "sudo pacman -S nlohmann-json")
    message(FATAL_ERROR "nlohmann-json is required to build this project")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

add_executable(cloudlet-server main.cpp
        ssl/ctx/ctx_create.cpp
        ssl/ctx/ctx_create.hpp
        sockets/listening_socket/listening_socket.cpp
        sockets/listening_socket/listening_socket.hpp
        sockets/socket.cpp
        sockets/socket.hpp
        error/server_error.hpp
        error/type.hpp
        sockets/epoll_socket.cpp
        sockets/epoll_socket.hpp
        handlers/accept.cpp
        handlers/accept.hpp
        connection/connection.cpp
        connection/connection.hpp
        connection/controller/connection_controller.cpp
        connection/controller/connection_controller.hpp
        handlers/package_handler.cpp
        handlers/package_handler.hpp
        database/database.cpp
        database/database.hpp
        database/user.hpp
        queue/send_queue.cpp
        queue/send_queue.hpp
        queue/domain/send.hpp
        queue/domain/send_type.hpp
        storage/storage.cpp
        storage/storage.hpp
        storage/domain/config.hpp
        database/i_database_gateway.hpp
        connection/controller/i_connection_controller_gateway.hpp
        queue/i_send_queue_gateway.hpp
        storage/i_storage_gateway.hpp
        database/file_info.hpp
        storage/domain/file.hpp
        crypto/crypto.cpp
        crypto/crypto.hpp
        crypto/i_crypto.hpp
        connection/downloading_file_info.cpp
        connection/downloading_file_info.hpp
)

target_compile_features(cloudlet-server PRIVATE cxx_std_23)

target_link_libraries(cloudlet-server
        PRIVATE
        cloudlet-protocol
        nlohmann_json::nlohmann_json)

target_link_libraries(cloudlet-server
        PRIVATE
        PkgConfig::PQXX
)

target_include_directories(cloudlet-server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
