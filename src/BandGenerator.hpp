#pragma once
#include <vector>
#include <array>
#include "dll_interface.h"

class BandGenerator {
private:
    // Die erste Reihe ist fixiert: {1, 2, 3, 4, 5, 6, 7, 8, 9} [cite: 1]
    const std::array<int, 9> first_row = {1, 2, 3, 4, 5, 6, 7, 8, 9};

    // Prüft Sudoku-Regeln innerhalb der ersten 3 Zeilen [cite: 1]
    bool isValid(const std::vector<int>& band, int index, int num) const;

    // Rekursiver Backtracking-Solver für Zeile 2 und 3 [cite: 1]
    void solveBand(std::vector<int>& band, int index, std::vector<std::vector<int>>& valid_bands);

    // Prüft mithilfe der DLL auf Kanonizität (MinLex) [cite: 1]
    bool isCanonicalBand(const std::vector<int>& band) const;

public:
    // Generiert die 416 kanonischen Bänder
    std::vector<std::vector<int>> generateBands();

    void printBand(const std::vector<int>& band) const;
};