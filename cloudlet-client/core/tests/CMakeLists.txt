find_package(GTest REQUIRED)

add_executable(client-core-tests json_serialization_test.cpp)

target_link_libraries(client-core-tests PRIVATE cloudlet-client-core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(client-core-tests)