find_package(TgBot QUIET)

if (NOT TgBot_FOUND)
    message(WARNING "Please, install TgBot in your system: ")
    message(STATUS "sudo pacman -S base-devel cmake boost openssl curl")
    message(STATUS "git clone https://github.com/reo7sp/tgbot-cpp.git")
    message(STATUS "cd tgbot-cpp")
    message(STATUS "cmake -B build -DCMAKE_BUILD_TYPE=Release")
    message(STATUS "cmake --build build -j$(nproc)")
    message(STATUS "sudo cmake --install build")
    message(FATAL_ERROR "TgBot is required to build this project")
endif()

find_package(libpqxx QUIET)

if (NOT libpqxx_FOUND)
    message(WARNING "Please, install libpqxx in your system: ")
    message(STATUS "sudo pacman -S libpqxx")
    message(FATAL_ERROR "libpqxx is required to build this project")
endif ()

add_executable(cloudlet-bot main.cpp)

target_link_libraries(cloudlet-bot PRIVATE TgBot::TgBot TermStyle::TermStyle)

