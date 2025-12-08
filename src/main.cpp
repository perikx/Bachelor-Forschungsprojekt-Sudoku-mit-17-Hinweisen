#include <iostream>
#include <vector>
#include "Sudoku.hpp"
#include "dll_interface.h"
#include "BandGenerator.hpp"

int main() {
    std::cout << "Sudoku 17 Clues Projekt - C++ Bandgenerierung & Verifikation" << std::endl;

    BandGenerator generator;
    // Schritt 1: Generiere alle kanonischen Bänder (Band 1)
    std::vector<std::vector<int>> bands = generator.generateBands();

    std::cout << "\n--- Alle gueltigen Kanonischen Baender gefunden ---" << std::endl;
    std::cout << "Anzahl der Bänder: " << bands.size() << std::endl;

    long long total_canonical_grids = 0;
    long long processed_bands = 0;
    long long found_17_clues = 0; // Zähler für gefundene Puzzles

    for (const auto& band : bands) {
        Sudoku s;

        // Band in das Sudoku kopieren (Zeile 1-3)
        for(size_t i = 0; i < 27; ++i) {
            s.setCell(i, band[i]);
        }

        // Schritt 2: Löse das Sudoku (suche EINE Vervollständigung)
        if (s.solve(27)) {

            // Schritt 3: MinLex Prüfung des vollen Grids
            char current_grid_char[81];
            char minlex_grid_char[81];

            // Grid aus der Klasse holen
            s.getGridSequence(current_grid_char);

            // Externe DLL aufrufen
            // SkbGridMin gibt 1 zurück, wenn current_grid_char == minlex_grid_char
            int is_minlex = SkbGridMin(current_grid_char, minlex_grid_char);

            if (is_minlex == 1) {
                // Das hier ist ein "Essentially Different" (ED) Sudoku
                total_canonical_grids++;

                // Schritt 4: Verifikation gegen Virtual Catalog
                long long catalog_id = 0;
                if (SkvGetIDGrid(minlex_grid_char, &catalog_id)) {
                    // Grid existiert im Katalog
                    char puzzle17[81];
                    if (SkvGetN17(catalog_id, puzzle17)) {
                        std::cout << "\n!!! 17-Clue Puzzle gefunden !!! ID: " << catalog_id << std::endl;
                        found_17_clues++;

                        // Puzzle ausgeben
                        std::cout << "Puzzle Grid:" << std::endl;
                        for(int r=0; r<9; ++r) {
                            for(int c=0; c<9; ++c) {
                                std::cout << (int)puzzle17[r*9+c] << " ";
                            }
                            std::cout << std::endl;
                        }
                    }
                }

                // Optional: Ausgabe alle 100 gefundenen
                if (total_canonical_grids % 100 == 0) {
                    std::cout << "Gefundenes ED Sudoku Nr. " << total_canonical_grids << std::endl;
                    s.printGrid();
                }
            }
        }

        processed_bands++;
        if (processed_bands % 100 == 0) {
            std::cout << "Bänder verarbeitet: " << processed_bands << "/" << bands.size() << "\r" << std::flush;
        }
    }

    std::cout << "\n\nVerarbeitung abgeschlossen." << std::endl;
    std::cout << "Gesamtzahl Essentially Different Sudokus (basierend auf first-solution): " << total_canonical_grids << std::endl;
    std::cout << "Gefundene 17-Hinweis-Puzzles: " << found_17_clues << std::endl;

    return 0;
}