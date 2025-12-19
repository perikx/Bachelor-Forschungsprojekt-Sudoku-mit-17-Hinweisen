#include "Sudoku.hpp"
#include <iomanip>
#include "dll_interface.h"

Sudoku::Sudoku() {
    grid.fill(0); // Alles auf 0 setzen
}

void Sudoku::setCell(int index, int value) {
    if (index >= 0 && index < 81) {
        grid[index] = value;
    }
}

int Sudoku::getCell(int index) const {
    return grid[index];
}

void Sudoku::printGrid() const {
    std::cout << "-------------------------" << std::endl;
    for (int i = 0; i < 9; ++i) {
        std::cout << "| ";
        for (int j = 0; j < 9; ++j) {
            std::cout << grid[i * 9 + j] << " ";
            if ((j + 1) % 3 == 0) std::cout << "| ";
        }
        std::cout << std::endl;
        if ((i + 1) % 3 == 0) std::cout << "-------------------------" << std::endl;
    }
}

bool Sudoku::isValid(int index, int num) const {
    int row = index / 9;
    int col = index % 9;

    // 1. Zeile prüfen
    int startRow = row * 9;
    for (int i = 0; i < 9; ++i) {
        if (grid[startRow + i] == num) return false;
    }

    // 2. Spalte prüfen
    for (int i = 0; i < 9; ++i) {
        if (grid[i * 9 + col] == num) return false;
    }

    // 3. 3x3 Block prüfen
    int startRowBlock = (row / 3) * 3;
    int startColBlock = (col / 3) * 3;

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            int currentIdx = (startRowBlock + r) * 9 + (startColBlock + c);
            if (grid[currentIdx] == num) return false;
        }
    }
    return true;
}

void Sudoku::getGridSequence(char* buffer) const {
    for (int i = 0; i < 81; ++i) {
        // Casting von int (0-9) zu char (binärer Wert 0-9)
        buffer[i] = static_cast<char>(grid[i]);
    }
}

// Hilfsfunktion: MRV-Zelle finden
static int nextEmptyMRV(const std::array<int,81>& grid) {
    int bestIdx = -1;
    int bestCount = 10;

    for (int idx = 0; idx < 81; ++idx) {
        if (grid[idx] != 0) continue;

        int row = idx / 9;
        int col = idx % 9;
        bool used[10] = {false};

        // Einschränkungen prüfen (Zeile, Spalte, Block)
        int startRow = row * 9;
        for (int c = 0; c < 9; ++c) used[ grid[startRow + c] ] = true;
        for (int r = 0; r < 9; ++r) used[ grid[r * 9 + col] ] = true;
        int br = (row / 3) * 3;
        int bc = (col / 3) * 3;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                used[ grid[(br + r) * 9 + (bc + c)] ] = true;
            }
        }

        int cnt = 0;
        for (int v = 1; v <= 9; ++v) if (!used[v]) ++cnt;

        if (cnt < bestCount) {
            bestCount = cnt;
            bestIdx = idx;
            if (cnt == 1) break; // Optimaler Fall: Nur eine Option
        }
    }
    return (bestIdx == -1) ? 81 : bestIdx;
}

bool Sudoku::solve(int /*index*/) {
    int idx = nextEmptyMRV(grid);
    if (idx == 81) return true;

    for (int num = 1; num <= 9; ++num) {
        if (isValid(idx, num)) {
            grid[idx] = num;
            if (solve(0)) return true; // Rekursion nutzt MRV erneut
            grid[idx] = 0;
        }
    }
    return false;
}

void Sudoku::findAllSolutionsStream(std::function<void(const std::array<int, 81>&)> onSolutionFound) {
    int idx = nextEmptyMRV(grid);

    if (idx == 81) {
        onSolutionFound(grid);
        return;
    }

    // MRV-Optimierung: Wir prüfen hier nur die validen Zahlen für diese spezifische Zelle
    for (int num = 1; num <= 9; ++num) {
        if (isValid(idx, num)) {
            grid[idx] = num;
            findAllSolutionsStream(onSolutionFound); // Rekursion
            grid[idx] = 0; // Backtracking
        }
    }
}