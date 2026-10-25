find_package(OpenSSL QUIET)

if(NOT OpenSSL_FOUND)
    message(WARNING "Please, install OpenSSL in your system: ")
    message(STATUS "sudo pacman -S openssl")
    message(FATAL_ERROR "OpenSSL is required to build this project")
endif()

add_library(cloudlet-protocol
        send/send.cpp
        send/send.hpp
        recv/recv.cpp
        recv/recv.hpp
        package/package.hpp
        PROTOCOL_SETTINGS.hpp
        error/protocol_error.hpp
        parsers/protocol_parser.cpp
        parsers/protocol_parser.hpp
        utils/bytes_cast.cpp
        utils/bytes_cast.hpp
        utils/send_all.cpp
        utils/send_all.hpp
        utils/recv_all.cpp
        utils/recv_all.hpp
        utils/recv_frame.cpp
        utils/recv_frame.hpp
        utils/send_frame.cpp
        utils/send_frame.hpp
        package/package_type.hpp)

target_compile_features(cloudlet-protocol PUBLIC cxx_std_23)

target_link_libraries(cloudlet-protocol
        PUBLIC
        OpenSSL::Crypto
        OpenSSL::SSL)

target_include_directories(cloudlet-protocol
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
        $<INSTALL_INTERFACE:include>
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)