cmake_minimum_required(VERSION 4.3)
project(untitled3)

set(CMAKE_CXX_STANDARD 20)

find_package(GTest CONFIG QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
        URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
    )
    FetchContent_MakeAvailable(googletest)
endif()

enable_testing()
add_executable(untitled3 main.cpp dynamic_array_test.cpp)
target_link_libraries(untitled3 PRIVATE GTest::gtest)

include(GoogleTest)
gtest_discover_tests(untitled3)
