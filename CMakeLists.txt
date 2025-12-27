cmake_minimum_required(VERSION 3.16)
project(OptimizedPricePointBook VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3 -march=native")
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -DDEBUG")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4 /O2")
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "include/*.h" "include/*.hpp")

# Create library
add_library(${PROJECT_NAME} STATIC ${SOURCES} ${HEADERS})

# Create executable for sample application
add_executable(${PROJECT_NAME}_sample src/main.cpp)
target_link_libraries(${PROJECT_NAME}_sample ${PROJECT_NAME})

# Create CLI application
add_executable(${PROJECT_NAME}_cli src/cli_app.cpp)
target_link_libraries(${PROJECT_NAME}_cli ${PROJECT_NAME})

# Create integration test executable
add_executable(${PROJECT_NAME}_integration_test tests/test_integration.cpp)
target_link_libraries(${PROJECT_NAME}_integration_test ${PROJECT_NAME})
add_test(NAME ${PROJECT_NAME}_integration_tests COMMAND ${PROJECT_NAME}_integration_test)

# Enable testing
enable_testing()

# Create simple test runner (no external dependencies)
add_executable(${PROJECT_NAME}_test_runner 
    tests/test_runner.cpp
    tests/test_memory_pool.cpp
    tests/test_price_level_map.cpp
    tests/test_order_book.cpp
    tests/test_order_book_manager.cpp
    tests/test_json_parser.cpp
    tests/test_event_processor.cpp
)
target_link_libraries(${PROJECT_NAME}_test_runner ${PROJECT_NAME})
add_test(NAME ${PROJECT_NAME}_simple_tests COMMAND ${PROJECT_NAME}_test_runner)

# Create benchmark test executable
add_executable(${PROJECT_NAME}_benchmark_test tests/test_benchmark.cpp)
target_link_libraries(${PROJECT_NAME}_benchmark_test ${PROJECT_NAME})
add_test(NAME ${PROJECT_NAME}_benchmark_tests COMMAND ${PROJECT_NAME}_benchmark_test)

# Create memory profiler test executable
add_executable(${PROJECT_NAME}_memory_profiler_test tests/test_memory_profiler.cpp)
target_link_libraries(${PROJECT_NAME}_memory_profiler_test ${PROJECT_NAME})
add_test(NAME ${PROJECT_NAME}_memory_profiler_tests COMMAND ${PROJECT_NAME}_memory_profiler_test)

# Create stress test executable
add_executable(${PROJECT_NAME}_stress_test tests/test_stress_test.cpp)
target_link_libraries(${PROJECT_NAME}_stress_test ${PROJECT_NAME})
add_test(NAME ${PROJECT_NAME}_stress_tests COMMAND ${PROJECT_NAME}_stress_test)

# Create benchmark runner test executable
add_executable(${PROJECT_NAME}_benchmark_runner_test tests/test_benchmark_runner.cpp)
target_link_libraries(${PROJECT_NAME}_benchmark_runner_test ${PROJECT_NAME})
add_test(NAME ${PROJECT_NAME}_benchmark_runner_tests COMMAND ${PROJECT_NAME}_benchmark_runner_test)

# Create benchmark suite sample application
add_executable(${PROJECT_NAME}_benchmark_suite src/benchmark_sample.cpp)
target_link_libraries(${PROJECT_NAME}_benchmark_suite ${PROJECT_NAME})

# Find and configure test framework (if available)
find_package(GTest QUIET)
if(GTest_FOUND)
    file(GLOB_RECURSE TEST_SOURCES "tests/*.cpp")
    add_executable(${PROJECT_NAME}_tests ${TEST_SOURCES})
    target_link_libraries(${PROJECT_NAME}_tests ${PROJECT_NAME} GTest::gtest GTest::gtest_main)
    add_test(NAME ${PROJECT_NAME}_tests COMMAND ${PROJECT_NAME}_tests)
endif()

# Installation
install(TARGETS ${PROJECT_NAME} DESTINATION lib)
install(DIRECTORY include/ DESTINATION include)