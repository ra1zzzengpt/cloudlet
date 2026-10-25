cmake_minimum_required(VERSION 3.31.6)
project(Cloudlet)

message(CLOUDLET)

include(FetchContent)

FetchContent_Declare(
        TermStyle
        GIT_REPOSITORY https://github.com/ra1zzzengpt/term-style.git
        GIT_TAG        v1.1
        GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(TermStyle)

add_subdirectory(cloudlet-protocol)
add_subdirectory(cloudlet-client)
add_subdirectory(cloudlet-server)
add_subdirectory(cloudlet-telegram-bot)
