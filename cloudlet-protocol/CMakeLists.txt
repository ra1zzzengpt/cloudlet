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
        package/package.cpp
        package/package.hpp
        PROTOCOL_SETTINGS.hpp
        error/protocol_error.hpp)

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