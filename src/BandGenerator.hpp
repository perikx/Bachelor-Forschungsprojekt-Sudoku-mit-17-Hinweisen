#pragma once
#pragma once
#include <vector>
#include <array>
#include <string>
#include "skbminlex_user.h"
#include <vector>

class BandGenerator {
private:
    // Die erste Reihe ist fixiert: [1, 2, 3, 4, 5, 6, 7, 8, 9]
    const std::array<int, 9> first_row = {1, 2, 3, 4, 5, 6, 7, 8, 9};

    // Prüft, ob ein Wert an einer bestimmten Stelle innerhalb des Bands gültig ist
    bool isValid(const std::vector<int>& band, int index, int num) const;

    // Rekursiver Backtracking-Solver nur für Zeile 2 und 3 des Bands
    void solveBand(std::vector<int>& band, int index, std::vector<std::vector<int>>& valid_bands);

    // TODO: Die Kern-Reduktionsfunktion
    // Diese Funktion würde prüfen, ob ein Band kanonisch ist 
    // (d.h. MinLex unter Permutation der Zeilen 2 & 3 und Spalten 1-3, 4-6, 7-9)
    bool isCanonicalBand(const std::vector<int>& band) const;

public:
    // Startet die Generierung aller gültigen, kanonischen Band 1 Konfigurationen
    std::vector<std::vector<int>> generateBands();

    // Debugging-Funktion
    void printBand(const std::vector<int>& band) const;
};