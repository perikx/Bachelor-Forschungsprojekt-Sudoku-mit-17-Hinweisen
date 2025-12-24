#include <iostream>
#include <cassert>
#include <cstring>
#include <vector>
#include <algorithm>
#include <iomanip>


#define private public
#include "../Sudoku_Solver.hpp"
#undef private

// Das spezifische ED Grid 415 bzw das Lex größte ED Grid
void fillGridWithED415(Grid& g) {
    const uint8_t data[81] = {
        1,2,3, 4,5,6, 7,8,9, // Zeile 0
        4,5,7, 8,9,3, 6,1,2, // Zeile 1
        9,8,6, 2,1,7, 3,5,4, // Zeile 2
        
        2,7,4, 5,3,8, 1,9,6, // Zeile 3
        5,3,1, 9,6,4, 8,2,7, // Zeile 4
        6,9,8, 7,2,1, 4,3,5, // Zeile 5
        
        3,4,2, 6,8,5, 9,7,1, // Zeile 6
        7,1,5, 3,4,9, 2,6,8, // Zeile 7
        8,6,9, 1,7,2, 5,4,3  // Zeile 8
    };
    std::memcpy(g.data(), data, 81);
}

void fillGridWithED415_Permuted12(Grid& g) {
    const uint8_t data[81] = {
        2,1,3, 4,5,6, 7,8,9, // Zeile 0 (Startet mit 2, 1... Map wird 2->1, 1->2)
        4,5,7, 8,9,3, 6,2,1, // Zeile 1
        9,8,6, 1,2,7, 3,5,4, // Zeile 2
        
        1,7,4, 5,3,8, 2,9,6, // Zeile 3
        5,3,2, 9,6,4, 8,1,7, // Zeile 4
        6,9,8, 7,1,2, 4,3,5, // Zeile 5
        
        3,4,1, 6,8,5, 9,7,2, // Zeile 6
        7,2,5, 3,4,9, 1,6,8, // Zeile 7
        8,6,9, 2,7,1, 5,4,3  // Zeile 8
    };
    std::memcpy(g.data(), data, 81);
}

void fillGridWithED368(Grid& g) {
    const uint8_t data[81] = {
        1, 2, 3,  4, 5, 6,  7, 8, 9, // Zeile 0
        4, 5, 7,  2, 8, 9,  6, 1, 3, // Zeile 1
        8, 6, 9,  7, 3, 1,  2, 5, 4, // Zeile 2
        
        2, 3, 1,  5, 6, 4,  8, 9, 7, // Zeile 3
        5, 8, 6,  9, 7, 3,  4, 2, 1, // Zeile 4
        9, 7, 4,  1, 2, 8,  3, 6, 5, // Zeile 5
        
        3, 1, 2,  6, 4, 5,  9, 7, 8, // Zeile 6
        6, 9, 8,  3, 1, 7,  5, 4, 2, // Zeile 7
        7, 4, 5,  8, 9, 2,  1, 3, 6  // Zeile 8
    };
    std::memcpy(g.data(), data, 81);
}

void fillGridWithED400(Grid& g) {
    const uint8_t data[81] = {
        1, 2, 3,  4, 5, 6,  7, 8, 9, // Zeile 0
        4, 5, 7,  3, 8, 9,  6, 1, 2, // Zeile 1
        8, 9, 6,  1, 7, 2,  3, 5, 4, // Zeile 2
        
        2, 3, 1,  5, 6, 4,  9, 7, 8, // Zeile 3
        6, 4, 9,  8, 1, 7,  5, 2, 3, // Zeile 4
        7, 8, 5,  2, 9, 3,  1, 4, 6, // Zeile 5
        
        3, 1, 2,  6, 4, 5,  8, 9, 7, // Zeile 6
        5, 7, 4,  9, 3, 8,  2, 6, 1, // Zeile 7
        9, 6, 8,  7, 2, 1,  4, 3, 5  // Zeile 8
    };
    std::memcpy(g.data(), data, 81);
}



void test_extractBand() {
    std::cout << "[Test] extractBand (Real Grid)... ";
    Sudoku_Solver solver;
    Grid g;
    fillGridWithED415(g);

    Band b0, b1, b2;
    solver.extractBand(g, 0, b0);
    solver.extractBand(g, 1, b1);
    solver.extractBand(g, 2, b2);

    // Test Band 0: Muss Zeile 0, 1, 2 des Grids enthalten
    // Spot Check: Zeile 2, Spalte 0 (Index 18 im Band) muss '9' sein (g[18])
    assert(b0[0] == 1); // g[0]
    assert(b0[9] == 4); // g[9]
    assert(b0[18] == 9); // g[18]
    
    // Test Band 1: Muss Zeile 3, 4, 5 des Grids enthalten
    // Spot Check: Zeile 3, Spalte 1 (Index 28 im Grid) -> Index 1 im Band
    // g[28] ist '7'. b1[1] sollte '7' sein.
    assert(b1[0] == 2); // g[27]
    assert(b1[1] == 7); // g[28]
    assert(b1[26] == 5); // Letztes Element Band 1 (g[53])

    std::cout << "OK" << std::endl;
}

void test_extractStack() {
    std::cout << "[Test] extractStack (Transposition Logic)... ";
    Sudoku_Solver solver;
    Grid g;
    fillGridWithED415(g);

    Band s0;
    solver.extractStack(g, 0, s0); // Stack 0 (Spalten 0, 1, 2)

    // Logik: 
    // Band-Zeile 0 = Grid-Spalte 0
    // Band-Zeile 1 = Grid-Spalte 1
    // Band-Zeile 2 = Grid-Spalte 2

    // Prüfe Band-Zeile 0 (Sollte Spalte 0 sein: 1, 4, 9, 2, 5, 6, 3, 7, 8)
    const uint8_t col0_expected[] = {1,4,9,2,5,6,3,7,8};
    for(int r=0; r<9; ++r) {
        assert(s0[r] == col0_expected[r]);
    }

    // Prüfe Band-Zeile 1 (Sollte Spalte 1 sein: 2, 5, 8, 7, 3, 9, 4, 1, 6)
    const uint8_t col1_expected[] = {2,5,8,7,3,9,4,1,6};
    for(int r=0; r<9; ++r) {
        assert(s0[9+r] == col1_expected[r]);
    }

    std::cout << "OK" << std::endl;
}

void test_transposeGrid() {
    std::cout << "[Test] transposeGrid... ";
    Grid g, t;
    fillGridWithED415(g);

    Sudoku_Solver::transposeGrid(g, t);

    // Spot Checks
    // g[1][0] ist 4 -> t[0][1] muss 4 sein
    assert(g[9] == 4);
    assert(t[1] == 4);

    // g[0][8] ist 9 -> t[8][0] muss 9 sein
    assert(g[8] == 9);
    assert(t[72] == 9);

    // g[8][0] ist 8 -> t[0][8] muss 8 sein
    assert(g[72] == 8);
    assert(t[8] == 8);

    std::cout << "OK" << std::endl;
}


void test_relabelBand() {
    std::cout << "[Test] relabelBand... ";
    Sudoku_Solver solver;
    Grid g;
    fillGridWithED415(g);
    
    // Wir holen Band 1 (Zeile 3,4,5): 2 7 4 ...
    Band b1;
    solver.extractBand(g, 1, b1);
    
    // b1 startet mit: 2, 7, 4, 5, 3, 8, 1, 9, 6
    // Map wird aufgebaut anhand dieser Reihenfolge:
    // 2->1, 7->2, 4->3, 5->4, 3->5, 8->6, 1->7, 9->8, 6->9
    
    Band out = solver.relabelBand(b1);

    // Check: Erste Zeile des Output-Bandes MUSS 1..9 sein
    for(int i=0; i<9; ++i) {
        assert(out[i] == i+1);
    }

    // Check: Zweite Zeile (Index 9)
    // Original b1[9] (Grid Zeile 4, Spalte 0) ist '5'.
    // Laut Map oben: 5 -> 4.
    // Also muss out[9] == 4 sein.
    assert(b1[9] == 5);
    assert(out[9] == 4);

    std::cout << "OK" << std::endl;
}

void swapSymbols(Grid& g, uint8_t v1, uint8_t v2) {
    for(int i=0; i<81; ++i) {
        if(g[i] == v1) g[i] = v2;
        else if(g[i] == v2) g[i] = v1;
    }
}

void test_compareGrids_WithPermutations() {
    std::cout << "[Test] compareGrids Advanced (Permutations)... ";
    Sudoku_Solver solver;
    
    // 1. Lade Baselines
    Grid base415, base368, base400;
    fillGridWithED415(base415);
    fillGridWithED368(base368);
    fillGridWithED400(base400);

    // --- TESTFALL A: Identität trotz Permutation (Isomorphie) ---
    // Wir nehmen ED415 und vertauschen 1 und 2. 
    // Das Grid sieht im Speicher anders aus, ist aber logisch das gleiche Sudoku.
    Grid perm415 = base415;
    swapSymbols(perm415, 1, 2); 
    
    // Das permuted Grid fängt jetzt mit "2 1 3..." an.
    // compareGrids sollte das erkennen und 0 zurückgeben.
    assert(solver.compareGrids(perm415, base415) == 0);

    // Test mit ED368 (Tausche 3 und 9)
    Grid perm368 = base368;
    swapSymbols(perm368, 3, 9);
    assert(solver.compareGrids(perm368, base368) == 0);


    // --- TESTFALL B: Kleiner (Pruning Success) ---
    // Wir nehmen das permutierte Grid und machen es an einer Stelle "kleiner".
    // Index 9 (Zeile 1, Spalte 0) ist bei ED415 eine '4'.
    // Wir setzen es auf '3'. Da '3' in Zeile 0 an Pos 2 steht (bei Original 1,2,3),
    // müssen wir aufpassen.
    // Einfacher: Wir verringern den Wert an Index 9 im PERMUTIERTEN Grid.
    
    Grid smaller = perm415; 
    // In perm415 ist Index 9 immer noch '4' (da wir nur 1&2 getauscht haben).
    // Wir setzen es auf ein Symbol, das nach dem Relabeling kleiner ist als 4.
    // Da 1 und 2 getauscht sind: Map[1]=2, Map[2]=1. Map[3]=3. 
    // Wir setzen Index 9 auf 2. 
    // Map[2] ergibt 1. 
    // Original an Index 9 ist 4.
    // Vergleich: 1 < 4 -> Return -1.
    smaller[9] = 2; 
    assert(solver.compareGrids(smaller, base415) == -1);


    // --- TESTFALL C: Größer (Kein Pruning) ---
    Grid larger = perm415;
    // Wir setzen Index 9 auf 8.
    // Map[8] = 8.
    // Original Index 9 = 4.
    // 8 > 4 -> Return 1.
    larger[9] = 8;
    assert(solver.compareGrids(larger, base415) == 1);

    std::cout << "OK" << std::endl;
}
int main() {
    std::cout << "=== Starte Unit Tests mit echten Grids ===" << std::endl;
    
    test_extractBand();
    test_extractStack();
    test_transposeGrid();
    test_relabelBand();
    test_compareGrids_WithPermutations();
    
    
    std::cout << "=== Alle Tests erfolgreich bestanden! ===" << std::endl;
    return 0;
}