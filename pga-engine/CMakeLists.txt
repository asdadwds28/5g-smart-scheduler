cmake_minimum_required(VERSION 3.20)
project(PGA_Engine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find OpenMP
find_package(OpenMP REQUIRED)

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)

# ========================================
# PGA Engine Library
# ========================================
add_library(pga_lib STATIC
    src/chromosome.cpp
    src/fitness.cpp
    src/genetic_operators.cpp
    src/population.cpp
)
target_link_libraries(pga_lib PUBLIC OpenMP::OpenMP_CXX)

# ========================================
# Sequential GA Executable (Baseline)
# ========================================
add_executable(pga_sequential src/pga_sequential.cpp)
target_link_libraries(pga_sequential PRIVATE pga_lib)

# ========================================
# Parallel GA Executable (OpenMP)
# ========================================
add_executable(pga_parallel src/pga_parallel.cpp)
target_link_libraries(pga_parallel PRIVATE pga_lib)

# ========================================
# Benchmark: Sequential vs Parallel
# ========================================
add_executable(benchmark benchmarks/benchmark_sequential_vs_parallel.cpp)
target_link_libraries(benchmark PRIVATE pga_lib)

# ========================================
# Tests
# ========================================
enable_testing()

add_executable(test_fitness tests/test_fitness.cpp)
target_link_libraries(test_fitness PRIVATE pga_lib)
add_test(NAME TestFitness COMMAND test_fitness)

add_executable(test_operators tests/test_operators.cpp)
target_link_libraries(test_operators PRIVATE pga_lib)
add_test(NAME TestOperators COMMAND test_operators)

# Print configuration
message(STATUS "========================================")
message(STATUS "PGA Engine Configuration:")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  OpenMP Found: ${OpenMP_CXX_FOUND}")
message(STATUS "  OpenMP Version: ${OpenMP_CXX_VERSION}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "========================================")
