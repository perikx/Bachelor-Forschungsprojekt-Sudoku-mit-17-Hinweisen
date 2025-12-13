cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)

if(NOT MSVC)
    # Optimierungsflags
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -flto -funroll-loops")
endif()


# Root-Ordner: Bachelor-Forschungsprojekt-Sudoku-mit-17-Hinweisen

# Der Source-Code liegt in ED_Generator/src
set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ED_Generator/src")

# Der Output soll in ED_Generator/generated_ED_Sudokus landen
set(DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/ED_Generator/generated_ED_Sudokus")

# Debug-Ausgabe zur Kontrolle
message(STATUS "-------------------------------------------------")
message(STATUS "Root Pfad:      ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "Source Pfad:    ${SRC_DIR}")
message(STATUS "Daten Ziel:     ${DATA_DIR}")
message(STATUS "-------------------------------------------------")

# Include Directories
include_directories("${SRC_DIR}")

# Ordner erstellen, falls er nicht existiert
file(MAKE_DIRECTORY "${DATA_DIR}")



add_executable(config_generator 
    "${SRC_DIR}/main.cpp" 
    "${SRC_DIR}/First_Band_Generator.cpp"
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(config_generator PRIVATE OpenMP::OpenMP_CXX)
endif()


target_compile_definitions(config_generator PRIVATE 
    CONFIG_OUTPUT_PATH=\"${DATA_DIR}/configs.bin\"
)



add_executable(config_reader 
    "${SRC_DIR}/main_reader.cpp" 
)


target_compile_definitions(config_reader PRIVATE 
    CONFIG_INPUT_PATH=\"${DATA_DIR}/configs.bin\"
    CONFIG_OUTPUT_PATH=\"${DATA_DIR}/config_string.txt\"
)

message(STATUS "Build konfiguriert.")