#include <iostream>
#include "Sudoku.hpp"
// ALTES INCLUDE: #include "sktvcat.h"
// NEU (mit dem von dir genannten Namen):
#include "Hskvcats.h" // Sollte SkvOpennBands deklarieren
#include "BandGenerator.hpp"

int main() {
    std::cout << "Sudoku 17 Clues Projekt - C++ Bandgenerierung Start" << std::endl;

    BandGenerator generator;
    std::vector<std::vector<int>> bands = generator.generateBands();

    std::cout << "\n--- Alle gueltigen Kanonischen Baender (Band 1) gefunden ---" << std::endl;
    std::cout << "Anzahl der kanonischen Baender: " << bands.size() << std::endl; // Erwartet: 44 oder 416

    // -------------------------------------------------------------
    // NEU: Für jedes Band das gesamte Sudoku fertigstellen (Schritt 2)
    // -------------------------------------------------------------
    long long total_canonical_grids = 0;

    for (const auto& band : bands) {
        Sudoku s;

        // Band in die ersten 3 Zeilen des Sudokus kopieren (Index 0-26)
        for(size_t i = 0; i < 27; ++i) {
            s.setCell(i, band[i]);
        }

        // Starte den Solver ab Row 4 / Index 27
        // Die Funktion solve gibt jetzt nur EINE mögliche Vervollständigung zurück!
        if (s.solve(27)) {
            // Das Sudoku ist vollständig gelöst.

            // HIER FEHLT NOCH: Die MinLex-Pruefung des GESAMTEN Grids (81 Zahlen)
            // Die DLLs bieten auch dafuer Funktionen (z.B. SkgGetMin aus skgminlex.lib).
            // Wuerden wir hier implementieren:
            // if (isCanonicalGrid(s)) {
            //     total_canonical_grids++;
            //     // TODO: Starte ClueFinder auf diesem Grid
            // }

            s.printGrid();
            total_canonical_grids++;
        } else {
            std::cout << "FEHLER: Kanonisches Band konnte nicht vervollstaendigt werden." << std::endl;
        }
    }

    std::cout << "\nGesamtzahl der gefundenen (teilweise noch unreduzierten) Sudoku-Gitter: " << total_canonical_grids << std::endl;


    return 0;
}