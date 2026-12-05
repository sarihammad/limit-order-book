cmake_minimum_required(VERSION 3.20)
project(LimitOrderBook VERSION 1.0 LANGUAGES CXX)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for maximum performance
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -flto -ffast-math -DNDEBUG")
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -fsanitize=address,undefined")
elseif(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /Oi /GL /DNDEBUG")
    set(CMAKE_CXX_FLAGS_DEBUG "/Od /Zi")
endif()

# Default to Release build
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)

# Demo executable
add_executable(demo
    src/simple_demo.cpp
)

# Verification test executable
add_executable(verification_test
    tests/verification_test.cpp
)

# Performance benchmark executable
add_executable(performance_benchmark
    benchmarks/performance_benchmark.cpp
)

# Batch-timed cancel latency (see README "Benchmarks")
add_executable(cancel_latency
    benchmarks/cancel_latency.cpp
)

# Link pthread for Linux
if(UNIX AND NOT APPLE)
    target_link_libraries(demo pthread)
    target_link_libraries(verification_test pthread)
    target_link_libraries(performance_benchmark pthread)
endif()

# Enable testing
enable_testing()
add_test(NAME VerificationTests COMMAND verification_test)

# Installation
install(TARGETS demo verification_test performance_benchmark cancel_latency
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include/lob
    FILES_MATCHING PATTERN "*.h"
)

# Print summary
message(STATUS "")
message(STATUS "=== Configuration Summary ===")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "")
message(STATUS "Build targets:")
message(STATUS "  - demo")
message(STATUS "  - verification_test")
message(STATUS "  - performance_benchmark")
message(STATUS "")

