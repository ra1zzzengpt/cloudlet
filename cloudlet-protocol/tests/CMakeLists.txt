find_package(GTest REQUIRED)

add_executable(protocol_tests bytes_test.cpp
        sizes_test.cpp)

target_link_libraries(protocol_tests PRIVATE cloudlet-protocol GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(protocol_tests)