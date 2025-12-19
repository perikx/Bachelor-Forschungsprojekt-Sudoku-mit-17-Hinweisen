cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

# Maximale Optimierung für Linux (GCC/Clang)
if(NOT MSVC)
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -mtune=native -flto -funroll-loops -fopenmp -Wall -Wextra")
    # Optional: PGO (Profile Guided Optimization) wäre der nächste Schritt, ist aber komplexer.
endif()

set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}") 
set(OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../ED_Generator")
file(MAKE_DIRECTORY "${OUTPUT_DIR}")

add_executable(config_generator 
    "${SRC_DIR}/main.cpp" 
    "${SRC_DIR}/First_Band_Generator.cpp"
    "${SRC_DIR}/Sudoku_Solver.cpp"
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(config_generator PRIVATE OpenMP::OpenMP_CXX)
endif()

set_target_properties(config_generator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIR}"
)