cmake_minimum_required(VERSION 3.16)
project(Dice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(dice dice.cpp)
target_include_directories(dice PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(dice_demo main.cpp)
target_link_libraries(dice_demo PRIVATE dice)

add_executable(dice_distributions distributions.cpp)
target_link_libraries(dice_distributions PRIVATE dice)

include(CTest)
if(BUILD_TESTING)
    add_executable(dice_tests tests.cpp)
    target_link_libraries(dice_tests PRIVATE dice)
    add_test(NAME dice_tests COMMAND dice_tests)
endif()
