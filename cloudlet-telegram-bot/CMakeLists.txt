find_package(TgBot CONFIG QUIET)

if(NOT TgBot_FOUND)
    include(FetchContent)

    FetchContent_Declare(
            tgbot_cpp
            GIT_REPOSITORY https://github.com/reo7sp/tgbot-cpp.git
            GIT_TAG bff3045898dfb4a8af624e58552dab9cd3087c1f
    )

    FetchContent_MakeAvailable(tgbot_cpp)
endif()


find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

add_executable(cloudlet-bot main.cpp)

target_link_libraries(cloudlet-bot PRIVATE TgBot::TgBot TermStyle::TermStyle PkgConfig::PQXX)

