cmake_minimum_required(VERSION 3.20)
project(MPI_Distributed VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find MPI and OpenMP
find_package(MPI REQUIRED)
find_package(OpenMP REQUIRED)

# Include PGA Engine headers
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${PROJECT_SOURCE_DIR}/../pga-engine/include)

# PGA Engine library (link from pga-engine)
add_library(pga_lib STATIC
    ../pga-engine/src/chromosome.cpp
    ../pga-engine/src/fitness.cpp
    ../pga-engine/src/genetic_operators.cpp
    ../pga-engine/src/population.cpp
)
target_link_libraries(pga_lib PUBLIC OpenMP::OpenMP_CXX)

# MPI Distributed library
add_library(mpi_lib STATIC
    src/island_model.cpp
    src/migration.cpp
    src/communicator.cpp
)
target_link_libraries(mpi_lib PUBLIC 
    pga_lib
    MPI::MPI_CXX
    OpenMP::OpenMP_CXX
)

# Main executable
add_executable(island_model_main src/main_distributed.cpp)
target_link_libraries(island_model_main PRIVATE mpi_lib)

message(STATUS "MPI Found: ${MPI_CXX_FOUND}")
message(STATUS "MPI Include: ${MPI_CXX_INCLUDE_PATH}")
