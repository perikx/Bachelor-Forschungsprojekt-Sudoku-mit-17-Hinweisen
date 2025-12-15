cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

if(NOT MSVC)
    # Optimization flags
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -flto -funroll-loops")
endif()

# Assume source files are in the same directory as CMakeLists or a src folder.

set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}") 

# Add the Sudoku Solver to the executable sources
add_executable(config_generator 
    "main.cpp" 
    "First_Band_Generator.cpp"
    "Sudoku_Solver.cpp"
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(config_generator PRIVATE OpenMP::OpenMP_CXX)
endif()

# Define output path as just the filename. 
# It will be saved in the directory where the program is executed.
target_compile_definitions(config_generator PRIVATE 
    CONFIG_OUTPUT_PATH="First_Bands.bin"
    CONFIG_INPUT_PATH="First_Bands.bin"
)

message(STATUS "Build configured. Output will be saved to current working directory.")