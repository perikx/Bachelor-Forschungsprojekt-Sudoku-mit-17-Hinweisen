cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

# Set the policy to handle imported targets properly
cmake_policy(SET CMP0111 NEW)

set(CMAKE_CXX_STANDARD 17)

# Definiere den Basis-Pfad
set(EXTERNAL_LIB_DIR ${CMAKE_SOURCE_DIR}/external/Virtual-catalog-DLL-main)

# Fügt den src-Ordner (für dll_interface.h) und den externen Ordner hinzu
include_directories(${CMAKE_SOURCE_DIR}/src ${EXTERNAL_LIB_DIR})


link_directories("${PROJECT_SOURCE_DIR}/external/Virtual-catalog-DLL-main/")

# -------------------------------------------------------------------
# Funktion zur Definition der Imported Library (KORRIGIERT)
# -------------------------------------------------------------------
function(add_imported_library lib_name)
    add_library(${lib_name} SHARED IMPORTED)

    # WICHTIG: IMPORTED_LOCATION = .dll, IMPORTED_IMPLIB = .lib
    set_target_properties(${lib_name} PROPERTIES
            IMPORTED_LOCATION "${EXTERNAL_LIB_DIR}/${lib_name}.dll"
            IMPORTED_IMPLIB "${EXTERNAL_LIB_DIR}/${lib_name}.lib"
    )

    # Fehlerprüfung: Prüft, ob beide Dateien physisch existieren
    if(NOT EXISTS "${EXTERNAL_LIB_DIR}/${lib_name}.lib")
        message(FATAL_ERROR "FEHLER: Die zwingend erforderliche Datei ${lib_name}.lib existiert nicht im Ordner: ${EXTERNAL_LIB_DIR}")
    endif()

    if(NOT EXISTS "${EXTERNAL_LIB_DIR}/${lib_name}.dll")
        message(FATAL_ERROR "FEHLER: Die zwingend erforderliche Datei ${lib_name}.dll existiert nicht im Ordner: ${EXTERNAL_LIB_DIR}")
    endif()
endfunction()

# Definiere alle Bibliotheken, die zum Linken benötigt werden
add_imported_library(skvcat)
add_imported_library(skbvcminlex)
add_imported_library(skbminlex)
add_imported_library(skgminlex)
add_imported_library(skbgridmin)


# --- Eigenes Executable ---
file(GLOB SOURCES "src/*.cpp")

add_executable(sudoku_solver ${SOURCES})

# Linkt ALLE IMPORTED Targets
target_link_libraries(
        Sudoku17Clues
        PRIVATE
        skbminlex.lib       # Für SkbGetBandChar
        skbgridmin.lib      # Für SkbGridMin
        skvcat.lib          # Für SkvGetIDGrid und SkvGetN17
        # ... weitere Bibliotheken, falls nötig ...
)

message(STATUS "Build-Konfiguration fuer Sudoku 17 Hinweise Projekt erfolgreich.")