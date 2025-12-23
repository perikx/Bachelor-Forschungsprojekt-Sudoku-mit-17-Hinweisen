cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

# --- Compiler Flags ---
if(NOT MSVC)
    # Optimierungen gelten sowohl für Generator als auch Tests
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -mtune=native -flto -funroll-loops -fopenmp -Wall -Wextra")
endif()

set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}") 
set(OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../ED_Generator")
file(MAKE_DIRECTORY "${OUTPUT_DIR}")

# --- Hauptprogramm ---
add_executable(Sudoku_Generator
    "${SRC_DIR}/main.cpp" 
    "${SRC_DIR}/First_Band_Generator.cpp"
    "${SRC_DIR}/Sudoku_Solver.cpp"
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(Sudoku_Generator PRIVATE OpenMP::OpenMP_CXX)
endif()

set_target_properties(Sudoku_Generator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${OUTPUT_DIR}"
)

# --- Tests ---
enable_testing() # Aktiviert CTest Funktionalität

add_executable(run_tests
    "${SRC_DIR}/tests/Test_Sudoku_Solver.cpp" # Deine Test-Datei
    "${SRC_DIR}/First_Band_Generator.cpp"     # Abhängigkeit 1
    "${SRC_DIR}/Sudoku_Solver.cpp"            # Abhängigkeit 2 (wichtig!)
    # WICHTIG: main.cpp hier NICHT inkludieren, da der Test seine eigene main() hat
)

# Damit der Test die Header (z.B. "Sudoku_Solver.hpp") im Hauptordner findet:
target_include_directories(run_tests PRIVATE "${SRC_DIR}")

# OpenMP auch für Tests linken (da deine Klassen omp.h nutzen)
if(OpenMP_CXX_FOUND)
    target_link_libraries(run_tests PRIVATE OpenMP::OpenMP_CXX)
endif()

# Registriert den Test, damit du später einfach 'ctest' tippen kannst
add_test(NAME AllUnitTests COMMAND run_tests)