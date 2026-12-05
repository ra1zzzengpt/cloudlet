find_package(GTest REQUIRED)

add_executable(protocol-tests bytes_test.cpp
        sizes_test.cpp)

target_link_libraries(protocol-tests PRIVATE cloudlet-protocol GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(protocol-tests)