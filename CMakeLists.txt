cmake_minimum_required(VERSION 3.20)
project(ticker_server CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(core src/ticker.cpp src/ticker_store.cpp
        include/ticker.hpp
        include/ticker_store.hpp
        include/command_handler.hpp
        src/command_handler.cpp
        include/socket.hpp
        src/socket.cpp
        src/client.cpp)
target_include_directories(core PUBLIC include)

add_executable(server src/main.cpp)
target_link_libraries(server PRIVATE core)

include(FetchContent)
FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(tests tests/test_ticker.cpp)
target_link_libraries(tests PRIVATE core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(tests)