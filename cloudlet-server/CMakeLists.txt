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

add_executable(cloudlet-server main.cpp
        ssl/ctx/ctx_create.cpp
        ssl/ctx/ctx_create.hpp
        sockets/listening_socket/listening_socket.cpp
        sockets/listening_socket/listening_socket.hpp
        sockets/socket.cpp
        sockets/socket.hpp
        error/error.cpp
        error/error.hpp
        error/type.hpp
        SERVER_SECRETS.hpp
        sockets/epoll_socket.cpp
        sockets/epoll_socket.hpp
        SERVER_SECRETS.hpp
        handlers/accept.cpp
        handlers/accept.hpp
        connection/connection.cpp
        connection/connection.hpp
        connection/controller/connection_controller.cpp
        connection/controller/connection_controller.hpp
        handlers/connection_handler.cpp
        handlers/connection_handler.hpp)

target_compile_features(cloudlet-server PRIVATE cxx_std_23)

target_link_libraries(cloudlet-server
        PRIVATE
        cloudlet-protocol
        nlohmann_json::nlohmann_json
        libpqxx::pqxx)

target_include_directories(cloudlet-server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
