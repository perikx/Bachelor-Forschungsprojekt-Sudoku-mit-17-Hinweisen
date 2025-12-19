cmake_minimum_required(VERSION 3.10)
project(Sudoku17Clues)

# Setzt die Policy für importierte Targets
cmake_policy(SET CMP0111 NEW)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Basis-Pfade definieren
set(EXTERNAL_LIB_DIR "${CMAKE_SOURCE_DIR}/external/Virtual-catalog-DLL-main")

# Header-Suche: src für dll_interface.h
include_directories("${CMAKE_SOURCE_DIR}/src")

# ----
# Funktion zur Definition der Imported Library
# ----
function(add_imported_library lib_name)
    add_library(${lib_name} SHARED IMPORTED)

    # Pfade zu .dll und .lib setzen
    set_target_properties(${lib_name} PROPERTIES
            IMPORTED_LOCATION "${EXTERNAL_LIB_DIR}/${lib_name}.dll"
            IMPORTED_IMPLIB "${EXTERNAL_LIB_DIR}/${lib_name}.lib"
    )

    # Existenzprüfung der Dateien
    if(NOT EXISTS "${EXTERNAL_LIB_DIR}/${lib_name}.lib")
        message(FATAL_ERROR "FEHLER: ${lib_name}.lib fehlt in: ${EXTERNAL_LIB_DIR}")
    endif()

    if(NOT EXISTS "${EXTERNAL_LIB_DIR}/${lib_name}.dll")
        message(FATAL_ERROR "FEHLER: ${lib_name}.dll fehlt in: ${EXTERNAL_LIB_DIR}")
    endif()
endfunction()

# Alle benötigten Bibliotheken registrieren
add_imported_library(skvcat)
add_imported_library(skbminlex)
add_imported_library(skbgridmin)
# add_imported_library(skbvcminlex)
# add_imported_library(skgminlex)

# --- Quellen sammeln ---
file(GLOB SOURCES "src/*.cpp")

# --- Executable erstellen ---
add_executable(Sudoku17Clues ${SOURCES}
        src/BandGenerator.cpp
        src/BandGenerator.cpp)

# --- Linken ---
target_link_libraries(
        Sudoku17Clues
        PRIVATE
        skbminlex       # Für SkbGetBandChar
        skbgridmin      # Für SkbGridMin
        skvcat          # Für SkvGetIDGrid und SkvGetN17
)

# ----
# Komfort-Funktion: DLLs in das Build-Verzeichnis kopieren
# ----
# Damit die .exe die DLLs beim Start findet
add_custom_command(TARGET Sudoku17Clues POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${EXTERNAL_LIB_DIR}/skvcat.dll"
        "${EXTERNAL_LIB_DIR}/skbminlex.dll"
        "${EXTERNAL_LIB_DIR}/skbgridmin.dll"
        $<TARGET_FILE_DIR:Sudoku17Clues>
)

message(STATUS "Build-Konfiguration für Sudoku 17 Hinweise Projekt erfolgreich abgeschlossen.")