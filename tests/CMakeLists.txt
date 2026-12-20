find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_executable(kv_tests
  store_test.cpp)
target_link_libraries(kv_tests PRIVATE kv_core GTest::gtest_main)
kv_set_warnings(kv_tests)
gtest_discover_tests(kv_tests)
