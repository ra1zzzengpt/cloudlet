find_package(OpenSSL QUIET)

if(NOT OpenSSL_FOUND)
    message(WARNING "Please, install OpenSSL in your system: ")
    message(STATUS "sudo pacman -S openssl")
    message(FATAL_ERROR "OpenSSL is required to build this project")
endif()

add_library(cloudlet-protocol main.cpp)

target_compile_features(cloudlet-protocol PUBLIC cxx_std_23)

target_link_libraries(cloudlet-protocol
        PUBLIC
        OpenSSL::Crypto
        OpenSSL::SSL)
