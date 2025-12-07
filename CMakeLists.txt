cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

set(CMAKE_CXX_STANDARD 17)

# Stellt sicher, dass C++ die Header-Dateien findet (.h)
include_directories(src external/Virtual-catalog-DLL)

# --- Externe Bibliotheken (DLLs/LIBs) ---
set(EXTERNAL_LIB_PATH ${CMAKE_SOURCE_DIR}/external/Virtual-catalog-DLL)

# Korrektur: Wir verwenden die genauen Namen Ihrer .lib-Dateien (OHNE Unterstrich)
find_library(SKTVCAT_LIB NAMES skvcat PATHS ${EXTERNAL_LIB_PATH} NO_DEFAULT_PATH)
find_library(SKBVC_LIB NAMES skbvcminlex PATHS ${EXTERNAL_LIB_PATH} NO_DEFAULT_PATH)
find_library(SKBMINLEX_LIB NAMES skbminlex PATHS ${EXTERNAL_LIB_PATH} NO_DEFAULT_PATH)
find_library(SKGMINLEX_LIB NAMES skgminlex PATHS ${EXTERNAL_LIB_PATH} NO_DEFAULT_PATH)
find_library(SKBGRIDMIN_LIB NAMES skbgridmin PATHS ${EXTERNAL_LIB_PATH} NO_DEFAULT_PATH)


# Fehlerprüfung: Bricht den Build ab, wenn die Haupt-LIBs NICHT gefunden wurden
if (NOT SKTVCAT_LIB OR NOT SKBVC_LIB)
    message(FATAL_ERROR "FEHLER: Die Haupt-LIB-Dateien wurden nicht gefunden! Bitte pruefen, ob 'skvcat.lib' und 'skbvcminlex.lib' im Ordner existieren.")
endif()

# --- Eigenes Executable ---
# GLOB sammelt alle .cpp Dateien in src/
file(GLOB SOURCES "src/*.cpp")

# Füge nur die .cpp Dateien zur Kompilierung hinzu
add_executable(sudoku_solver ${SOURCES})

# Linkt ALLE gefundenen Bibliotheken
target_link_libraries(sudoku_solver PUBLIC
        ${SKTVCAT_LIB}
        ${SKBVC_LIB}
        ${SKBMINLEX_LIB}
        ${SKGMINLEX_LIB}
        ${SKBGRIDMIN_LIB}
)

message(STATUS "Build-Konfiguration fuer Sudoku 17 Hinweise Projekt erfolgreich.")