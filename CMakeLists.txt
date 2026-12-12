cmake_minimum_required(VERSION 3.14)
project(Lab3 CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
elseif(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
endif()

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_library(lab3core INTERFACE)
target_include_directories(lab3core INTERFACE include)
target_compile_features(lab3core INTERFACE cxx_std_20)

add_executable(demo src/main.cpp)
target_link_libraries(demo PRIVATE lab3core)

enable_testing()
add_executable(tests tests/tests.cpp)
target_link_libraries(tests PRIVATE lab3core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(tests)
