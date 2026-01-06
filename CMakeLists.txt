cmake_minimum_required(VERSION 3.14)

project(opensse_benchmark
    VERSION 1.0.0
    DESCRIPTION "OpenSSE Searchable Encryption Benchmark Suite"
    LANGUAGES CXX
)

# ============================================================================
# Build Options
# ============================================================================

option(ENABLE_TESTS "Build unit tests" ON)
option(ENABLE_ASAN "Enable Address Sanitizer" OFF)
option(ENABLE_TSAN "Enable Thread Sanitizer" OFF)
option(USE_SYSTEM_OPENSSE "Use system-installed OpenSSE" OFF)

set(OPENSSE_PATH "" CACHE PATH "Path to OpenSSE installation")

# ============================================================================
# C++ Standard and Compiler Flags
# ============================================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDEs
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler-specific flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wno-unused-parameter
    )
    
    # Release optimizations
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O3 -DNDEBUG)
        if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
            add_compile_options(-march=native -mtune=native)
        endif()
    endif()
    
    # Debug flags
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        add_compile_options(-g -O0)
    endif()
    
    # Sanitizers
    if(ENABLE_ASAN)
        add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address)
    endif()
    
    if(ENABLE_TSAN)
        add_compile_options(-fsanitize=thread)
        add_link_options(-fsanitize=thread)
    endif()
endif()

# MSVC flags
if(MSVC)
    add_compile_options(/W4 /permissive-)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2)
    endif()
endif()

# ============================================================================
# Find Dependencies
# ============================================================================

# OpenSSL
find_package(OpenSSL REQUIRED)
message(STATUS "OpenSSL version: ${OPENSSL_VERSION}")
message(STATUS "OpenSSL include: ${OPENSSL_INCLUDE_DIR}")

# Threads
find_package(Threads REQUIRED)

# RocksDB (optional, for persistent storage)
find_package(RocksDB QUIET)
if(RocksDB_FOUND)
    message(STATUS "RocksDB found: ${RocksDB_LIBRARIES}")
    add_definitions(-DHAVE_ROCKSDB)
else()
    message(STATUS "RocksDB not found - using in-memory storage only")
endif()

# gRPC (optional, for client-server mode)
find_package(gRPC QUIET)
if(gRPC_FOUND)
    message(STATUS "gRPC found")
    add_definitions(-DHAVE_GRPC)
endif()

# nlohmann_json for JSON handling
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

# ============================================================================
# OpenSSE Library (if available)
# ============================================================================

# Try to find OpenSSE
if(OPENSSE_PATH)
    set(CMAKE_PREFIX_PATH ${OPENSSE_PATH} ${CMAKE_PREFIX_PATH})
endif()

find_library(OPENSSE_DIANA_LIB 
    NAMES diana diana_client
    PATHS ${OPENSSE_PATH}/lib ${OPENSSE_PATH}
    PATH_SUFFIXES lib lib64
)

find_library(OPENSSE_SOPHOS_LIB
    NAMES sophos sophos_client  
    PATHS ${OPENSSE_PATH}/lib ${OPENSSE_PATH}
    PATH_SUFFIXES lib lib64
)

find_library(OPENSSE_CRYPTO_LIB
    NAMES sse_crypto crypto_tk
    PATHS ${OPENSSE_PATH}/lib ${OPENSSE_PATH}
    PATH_SUFFIXES lib lib64
)

find_path(OPENSSE_INCLUDE_DIR
    NAMES sse/schemes/diana/diana_client.hpp
          diana/diana_client.hpp
    PATHS ${OPENSSE_PATH}/include ${OPENSSE_PATH}
    PATH_SUFFIXES include
)

if(OPENSSE_DIANA_LIB AND OPENSSE_INCLUDE_DIR)
    message(STATUS "OpenSSE found:")
    message(STATUS "  Include: ${OPENSSE_INCLUDE_DIR}")
    message(STATUS "  Diana: ${OPENSSE_DIANA_LIB}")
    message(STATUS "  Sophos: ${OPENSSE_SOPHOS_LIB}")
    set(HAVE_OPENSSE TRUE)
    add_definitions(-DHAVE_OPENSSE)
else()
    message(STATUS "OpenSSE not found - using standalone implementations only")
    message(STATUS "  To use OpenSSE, specify -DOPENSSE_PATH=/path/to/opensse-schemes/build")
    set(HAVE_OPENSSE FALSE)
endif()

# ============================================================================
# Source Files
# ============================================================================

file(GLOB_RECURSE BENCHMARK_SOURCES
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    ${CMAKE_SOURCE_DIR}/src/*/*.cpp
)

set(BENCHMARK_HEADERS
    include/benchmark.hpp
    include/dataset_loader.hpp
    include/metrics.hpp
    include/json_exporter.hpp
    include/security_analyzer.hpp
    include/schemes.hpp
    include/crypto_utils.hpp
)

# ============================================================================
# Main Executable
# ============================================================================

add_executable(opensse_benchmark ${BENCHMARK_SOURCES})

target_include_directories(opensse_benchmark PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${OPENSSL_INCLUDE_DIR}
)

target_link_libraries(opensse_benchmark PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    Threads::Threads
    nlohmann_json::nlohmann_json
)

# Link OpenSSE if available
if(HAVE_OPENSSE)
    target_include_directories(opensse_benchmark PRIVATE ${OPENSSE_INCLUDE_DIR})
    if(OPENSSE_DIANA_LIB)
        target_link_libraries(opensse_benchmark PRIVATE ${OPENSSE_DIANA_LIB})
    endif()
    if(OPENSSE_SOPHOS_LIB)
        target_link_libraries(opensse_benchmark PRIVATE ${OPENSSE_SOPHOS_LIB})
    endif()
    if(OPENSSE_CRYPTO_LIB)
        target_link_libraries(opensse_benchmark PRIVATE ${OPENSSE_CRYPTO_LIB})
    endif()
endif()

# Link RocksDB if available
if(RocksDB_FOUND)
    target_link_libraries(opensse_benchmark PRIVATE RocksDB::rocksdb)
endif()

# ============================================================================
# Tests
# ============================================================================

if(ENABLE_TESTS)
    enable_testing()

    # Fetch Google Test
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.14.0
    )
    FetchContent_MakeAvailable(googletest)

    # Add tests only if test sources exist
    if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_benchmark.cpp AND EXISTS ${CMAKE_SOURCE_DIR}/tests/test_schemes.cpp)
        add_executable(test_benchmark
            tests/test_benchmark.cpp
            tests/test_schemes.cpp
            src/dataset_loader.cpp
            src/metrics.cpp
            src/schemes/baseline_sse.cpp
        )

        target_include_directories(test_benchmark PRIVATE
            ${CMAKE_SOURCE_DIR}/include
            ${OPENSSL_INCLUDE_DIR}
        )

        target_link_libraries(test_benchmark PRIVATE
            GTest::gtest_main
            OpenSSL::SSL
            OpenSSL::Crypto
            Threads::Threads
            nlohmann_json::nlohmann_json
        )

        include(GoogleTest)
        gtest_discover_tests(test_benchmark)
    else()
        message(STATUS "Test sources not found - skipping tests target")
    endif()
endif()

# ============================================================================
# Installation
# ============================================================================

install(TARGETS opensse_benchmark
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include/opensse_benchmark
)

# ============================================================================
# Summary
# ============================================================================

message(STATUS "")
message(STATUS "========== OpenSSE Benchmark Configuration ==========")
message(STATUS "Build type:      ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard:    ${CMAKE_CXX_STANDARD}")
message(STATUS "C++ Compiler:    ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "OpenSSL:         ${OPENSSL_VERSION}")
message(STATUS "OpenSSE:         ${HAVE_OPENSSE}")
message(STATUS "RocksDB:         ${RocksDB_FOUND}")
message(STATUS "gRPC:            ${gRPC_FOUND}")
message(STATUS "Tests:           ${ENABLE_TESTS}")
message(STATUS "ASAN:            ${ENABLE_ASAN}")
message(STATUS "TSAN:            ${ENABLE_TSAN}")
message(STATUS "=====================================================")
message(STATUS "")
