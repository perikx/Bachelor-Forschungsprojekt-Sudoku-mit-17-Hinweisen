#include "Sudoku.hpp"
#include <iomanip> // Für schönere Ausgabe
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
        // Casting von int (0-9) zu char (binärer Wert 0-9, nicht ASCII '0'-'9')
        buffer[i] = static_cast<char>(grid[i]);
    }
}

bool Sudoku::solve(int index) {
    // Abbruchbedingung: Wenn wir bei Index 81 sind, ist das Grid voll
    if (index == 81) {
        return true;
    }

    // Wenn Feld schon belegt (z.B. durch Hinweise oder Initialisierung), überspringen
    if (grid[index] != 0) {
        return solve(index + 1);
    }

    // Zahlen 1-9 probieren
    for (int num = 1; num <= 9; ++num) {
        if (isValid(index, num)) {
            grid[index] = num; // Setzen

            if (solve(index + 1)) { // Rekursion
                return true;
            }

            grid[index] = 0; // Backtracking (Zurücksetzen)
        }
    }

    return false; // Keine Lösung gefunden
}//
// Created by bob83 on 12/7/2025.
//