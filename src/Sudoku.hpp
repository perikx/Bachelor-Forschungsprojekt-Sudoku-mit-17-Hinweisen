#pragma once
#include <vector>
#include <iostream>
#include <array>
#include "dll_interface.h"
#include <functional>

class Sudoku {
private:
    // Das Grid ist ein flaches Array mit 81 Einträgen (0-80)
    // 0 = leeres Feld
    std::array<int, 81> grid;

public:
    // Konstruktor: Erstellt leeres Grid
    Sudoku();

    // Hilfsfunktionen
    void printGrid() const;
    bool isValid(int index, int num) const;
    void findAllSolutionsStream(std::function<void(const std::array<int, 81>&)> onSolutionFound);
    // Der Solver (Backtracking)
    // Gibt true zurück, wenn eine Lösung gefunden wurde
    bool solve(int index = 0);

    // Setter für Tests (z.B. um Bänder zu setzen)
    void setCell(int index, int value);
    int getCell(int index) const;
    // Schreibt das Grid in einen Char-Buffer (für die DLL)
    void getGridSequence(char* buffer) const;
};