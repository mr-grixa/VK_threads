cmake_minimum_required(VERSION 3.14)
project(futex_mutex)

set(CMAKE_CXX_STANDARD 20)

# Скачиваем GTest автоматически
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

add_executable(futex_mutex_test futex_mutex_test.cpp)

target_link_libraries(futex_mutex_test
    PRIVATE
        GTest::gtest_main
        pthread
)

include(GoogleTest)
gtest_discover_tests(futex_mutex_test)