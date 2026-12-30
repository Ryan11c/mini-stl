cmake_minimum_required(VERSION 3.24)

project(ministl VERSION 0.1.0 LANGUAGES CXX)

# for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(PROJECT_IS_TOP_LEVEL AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# header only
add_library(ministl INTERFACE)
add_library(ministl::ministl ALIAS ministl)

target_include_directories(ministl INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(ministl INTERFACE cxx_std_20)

# warnings + sanitizers
option(MINISTL_SANITIZE "Enable AddressSanitizer + UBSan in Debug builds" ON)

add_library(ministl_dev_flags INTERFACE)
target_compile_options(ministl_dev_flags INTERFACE
  $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
  $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic -Wshadow -Wconversion>
)
if(MINISTL_SANITIZE AND NOT MSVC)
  set(_san -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_compile_options(ministl_dev_flags INTERFACE $<$<CONFIG:Debug>:${_san}>)
  target_link_options(ministl_dev_flags INTERFACE $<$<CONFIG:Debug>:${_san}>)
endif()

add_executable(ministl_playground src/main.cpp)
target_link_libraries(ministl_playground PRIVATE ministl ministl_dev_flags)

option(MINISTL_BUILD_TESTS "Build the ministl tests" ${PROJECT_IS_TOP_LEVEL})

if(MINISTL_BUILD_TESTS)
  enable_testing()

  include(FetchContent)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # windows
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  add_executable(ministl_tests
    tests/unique_ptr/basic_test.cpp
    tests/unique_ptr/release_reset_test.cpp
    tests/unique_ptr/deleter_test.cpp
    tests/unique_ptr/array_test.cpp
    tests/unique_ptr/complete_test.cpp
    tests/vector/basic_test.cpp
    tests/vector/raw_memory_test.cpp
    tests/vector/modifiers_test.cpp
    tests/vector/complete_test.cpp
    tests/shared_ptr/basic_test.cpp
    tests/shared_ptr/control_block_test.cpp
    tests/shared_ptr/deleter_test.cpp
    tests/shared_ptr/weak_test.cpp
    tests/unordered_map/basic_test.cpp
    tests/unordered_map/iterators_test.cpp
    tests/optional/basic_test.cpp
    tests/string/basic_test.cpp
  )
  target_include_directories(ministl_tests PRIVATE tests) # tracked.hpp
  target_link_libraries(ministl_tests PRIVATE ministl ministl_dev_flags GTest::gtest_main)

  include(GoogleTest)
  gtest_discover_tests(ministl_tests)
endif()
