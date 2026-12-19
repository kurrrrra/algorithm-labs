cmake_minimum_required(VERSION 3.16)
project(DynamicArray LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(array_demo main.cpp)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest REQUIRED)
    add_executable(array_tests tests/myArrayTest.cpp)
    target_link_libraries(array_tests PRIVATE GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(array_tests)
endif()
