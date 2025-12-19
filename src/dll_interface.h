//
// Created by bob83 on 12/7/2025.
//

#ifndef SUDOKU17CLUES_DLL_INTERFACE_H
#define SUDOKU17CLUES_DLL_INTERFACE_H

#ifdef _WIN32
  #define DLL_IMPORT __declspec(dllimport)
  // Auf 64-Bit (x64) lassen wir DLL_CALL leer!
  #ifdef _M_X64
    #define DLL_CALL
  #else
    #define DLL_CALL __stdcall
  #endif
#else
  #define DLL_IMPORT
  #define DLL_CALL
#endif
// ... Rest der Datei bleibt gleich ...

#ifdef __cplusplus
extern "C" {
#endif

    // ----
    // Deklarationen für Funktionen aus den Virtual Catalog DLLs
    // ----

    // Funktion aus skbminlex.lib / skbminlex.dll
    DLL_IMPORT int DLL_CALL SkbGetBandChar(char* band, char* canonical_band);

    // Funktion aus skbgridmin.lib / skbgridmin.dll
    DLL_IMPORT int DLL_CALL SkbGridMin(char* grid, char* canonical_grid);

    // Funktion aus skvcat.lib / skvcat.dll
    DLL_IMPORT int DLL_CALL SkvGetIDGrid(char* grid, long long* id);

    // Funktion aus skvcat.lib / skvcat.dll
    DLL_IMPORT int DLL_CALL SkvGetN17(long long id, char* min_puzzle);

#ifdef __cplusplus
}
#endif

#endif //SUDOKU17CLUES_DLL_INTERFACE_H