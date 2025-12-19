#include "BandGenerator.hpp"
#include <algorithm>
#include <iostream>
#include "dll_interface.h"

using std::vector;

// Prüft Sudoku-Regeln innerhalb der ersten 3 Zeilen (Band 1)
bool BandGenerator::isValid(const vector<int>& band, int index, int num) const {
    if (index < 9) {
        return band[index] == num; // Reihe 1 ist fixiert
    }

    int row = index / 9;
    int col = index % 9;

    // 1. Spalten-Check gegen darüberliegende Zeilen im Band
    if (first_row[col] == num) return false;
    if (row == 2 && band[9 + col] == num) return false;

    // 2. 3x3 Block-Check (nur für die ersten 3 Zeilen relevant)
    int start_col_block = (col / 3) * 3;

    for (int r = 0; r <= row; ++r) {
        for (int c = 0; c < 3; ++c) {
            int block_idx_flat = r * 9 + start_col_block + c;

            if (block_idx_flat == index) continue;

            if (block_idx_flat < 9) {
                if (first_row[block_idx_flat] == num) return false;
            }
            else if (block_idx_flat < index) {
                if (band[block_idx_flat] == num) return false;
            }
        }
    }
    return true;
}

// Rekursiver Backtracking-Solver für Zeile 2 und 3
void BandGenerator::solveBand(vector<int>& band, int index, vector<vector<int>>& valid_bands) {
    if (index == 27) {
        // Kernreduktion: Nur kanonische Bänder (MinLex) speichern
        if (isCanonicalBand(band)) {
            valid_bands.push_back(band);
        }
        return;
    }

    int row_start = (index / 9) * 9;
    for (int num = 1; num <= 9; ++num) {

        // Zeilen-Check: Zahl darf in der aktuellen Zeile noch nicht vorkommen
        bool already_in_row = false;
        for (int i = row_start; i < index; ++i) {
            if (band[i] == num) {
                already_in_row = true;
                break;
            }
        }
        if (already_in_row) continue;

        if (isValid(band, index, num)) {
            band[index] = num;
            solveBand(band, index + 1, valid_bands);
            band[index] = 0; // Backtracking
        }
    }
}

// Die Kernreduktionsfunktion unter Verwendung der MinLex-DLL
bool BandGenerator::isCanonicalBand(const std::vector<int>& band) const {
    if (band.size() != 27) return false;

    // Puffer für die DLL (erwartet binäre Werte 1-9, kein ASCII)
    char current_band_char[27];
    for (int i = 0; i < 27; ++i) {
        current_band_char[i] = static_cast<char>(band[i]);
    }

    char canonical_band_char[27];

    // SkbGetBandChar aus skbminlex.dll aufrufen
    // Rückgabewert 1 bedeutet: Das Band ist bereits in der minimalen (kanonischen) Form.
    int is_minlex = SkbGetBandChar(current_band_char, canonical_band_char);

    return (is_minlex == 1);
}

vector<vector<int>> BandGenerator::generateBands() {
    vector<vector<int>> valid_bands;
    vector<int> band(27, 0);

    // Erste Reihe fixieren: {1, 2, 3, 4, 5, 6, 7, 8, 9}
    std::copy(first_row.begin(), first_row.end(), band.begin());

    // Start der Rekursion ab Zeile 2 (Index 9)
    solveBand(band, 9, valid_bands);

    return valid_bands;
}

void BandGenerator::printBand(const vector<int>& band) const {
    std::cout << "Kanonisches Band 1:" << std::endl;
    for (size_t i = 0; i < 3; ++i) {
        for (size_t j = 0; j < 9; ++j) {
            std::cout << band[i * 9 + j] << " ";
        }
        std::cout << std::endl;
    }
}