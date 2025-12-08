#include "BandGenerator.hpp"
#include <algorithm>
#include <iostream>
#include "dll_interface.h"
using std::vector;

// Setzt die Zahl an Index 0-80 des gesamten Sudokus. 
// Hier: Index 0-26 des Bandes (Row 1-3)
bool BandGenerator::isValid(const vector<int>& band, int index, int num) const {

    // Die ersten 9 Indizes sind die erste Reihe (first_row)
    if (index < 9) {
        // Sollte nicht passieren, da first_row fix ist
        return band[index] == num;
    }

    int row = index / 9; // 1 oder 2 (für Row 2 und 3)
    int col = index % 9; // 0 bis 8

    // 1. Spalten-Check (Prüft Row 2 oder 3 gegen Row 1 und ggf. Row 2)
    // Row 1 (Index: col)
    if (first_row[col] == num) return false;
    
    // Row 2 (Index: 9 + col)
    if (row == 2 && band[9 + col] == num) return false; 
    
    // 2. Block-Check (3x3 Block-Regel im Band 1)
    int start_row_block = 0; // Immer Zeile 1
    int start_col_block = (col / 3) * 3;

    // Prüfe nur die bereits gesetzten Zellen im aktuellen Block (Rows 1 bis aktuelle Row)
    for (int r = start_row_block; r <= row; ++r) {
        for (int c = 0; c < 3; ++c) {
            int block_idx_flat = r * 9 + start_col_block + c;
            
            // Wenn wir in der aktuellen Zelle sind, überspringen
            if (block_idx_flat == index) continue;

            // Wenn der Block-Index zur ersten Reihe gehört (0-8)
            if (block_idx_flat < 9) {
                if (first_row[block_idx_flat] == num) return false;
            } 
            // Wenn der Block-Index zur zweiten oder dritten Reihe gehört (9-26)
            else if (block_idx_flat < index) {
                if (band[block_idx_flat] == num) return false;
            }
        }
    }

    // ACHTUNG: Der Row-Check (jede Zahl nur einmal pro Zeile) ist implizit durch 
    // das Backtracking-Design gewährleistet.

    return true;
}


// Rekursion zum Befüllen von Zeile 2 (Index 9-17) und Zeile 3 (Index 18-26)
void BandGenerator::solveBand(vector<int>& band, int index, vector<vector<int>>& valid_bands) {

    if (index == 27) {
        if (isCanonicalBand(band)) {
            valid_bands.push_back(band);
        }
        return;
    }

    for (int num = 1; num <= 9; ++num) {
        
        // Die Zahl muss in der aktuellen Zeile noch nicht verwendet worden sein
        int row_start = (index / 9) * 9;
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
            band[index] = 0; // Backtracking Reset
        }
    }
}

// TODO: Diese Funktion MUSS noch mit den MinLex-Prüfungen (DLLs) implementiert werden!
// Die isCanonicalBand-Funktion in BandGenerator.cpp:
bool BandGenerator::isCanonicalBand(const std::vector<int>& band) const {

    if (band.size() != 27) {
        std::cerr << "Fehler: Bandgroesse ist nicht 27." << std::endl;
        return false;
    }

    // Die DLL-Funktion SkbGetBandChar erwartet ein C-Array von 27 CHARs
    // wobei CHARs die Werte 1 bis 9 enthalten (NICHT ASCII '1' bis '9').
    char current_band_char[27];

    // Konvertierung von int (1-9) nach char (1-9).
    for (int i = 0; i < 27; ++i) {
        // ACHTUNG: Die Umwandlung von int auf char sollte den Wert beibehalten.
        current_band_char[i] = (char)band[i];
    }

    char canonical_band_char[27]; // Puffer für das normalisierte Ergebnis

    // SkbGetBandChar gibt 1 zurueck, wenn das uebergebene Band bereits kanonisch war.
    // Die Funktion ist in skbminlex.h deklariert und verwendet skbminlex.lib.
    int is_minlex = SkbGetBandChar(current_band_char, canonical_band_char);

    // Wenn der Rückgabewert 1 ist, ist das Band kanonisch (MinLex).
    if (is_minlex == 1) {
        return true;
    }

    return false;
}

vector<vector<int>> BandGenerator::generateBands() {
    vector<vector<int>> valid_bands;
    // Das Band besteht aus 3 Reihen (27 Zellen)
    vector<int> band(27, 0); 
    
    // Die erste Reihe ist fix: first_row in das Band kopieren (Index 0-8)
    std::copy(first_row.begin(), first_row.end(), band.begin());

    // Starte den Solver ab Index 9 (der ersten Zelle von Row 2)
    solveBand(band, 9, valid_bands);
    
    return valid_bands;
}

void BandGenerator::printBand(const vector<int>& band) const {
    std::cout << "Band 1 (Rows 1-3):" << std::endl;
    std::cout << "---------------------------------" << std::endl;
    for (size_t i = 0; i < 3; ++i) {
        std::cout << "| ";
        for (size_t j = 0; j < 9; ++j) {
            std::cout << band[i * 9 + j] << " ";
            if ((j + 1) % 3 == 0) std::cout << "| ";
        }
        std::cout << std::endl;
        if ((i + 1) % 3 == 0) std::cout << "---------------------------------" << std::endl;
    }
}