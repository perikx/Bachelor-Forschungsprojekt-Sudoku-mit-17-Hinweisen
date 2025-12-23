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

void test_relabelGrid() {
    std::cout << "[Test] relabelGrid... ";
    Sudoku_Solver solver;
    Grid g, out;
    fillGridWithED415(g);

    // TEST 1: Identität
    // Da ED415 in der ersten Zeile schon 1..9 ist, 
    // sollte relabelGrid das Grid NICHT verändern.
    solver.relabelGrid(g, out);
    for(int i=0; i<81; ++i) assert(g[i] == out[i]);

    // TEST 2: Echtes Relabeling
    // Wir vertauschen im Input-Grid alle 1er und 2er.
    // Die erste Zeile wird also: 2 1 3 4 5 6 7 8 9
    // relabelGrid muss erkennen: 
    //   Position 0 hat Wert 2 -> Map[2] = 1
    //   Position 1 hat Wert 1 -> Map[1] = 2
    // Das Ergebnis muss wieder das originale ED415 Grid sein!
    Grid permuted = g;
    for(int i=0; i<81; ++i) {
        if (permuted[i] == 1) permuted[i] = 2;
        else if (permuted[i] == 2) permuted[i] = 1;
    }

    // Jetzt ist permuted[0] == 2.
    solver.relabelGrid(permuted, out);

    // Das Ergebnis muss exakt dem Original entsprechen (1 an Pos 0, 2 an Pos 1...)
    for(int i=0; i<81; ++i) {
        assert(out[i] == g[i]);
    }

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

void test_compareGridsLex() {
    std::cout << "[Test] compareGridsLex... ";
    Sudoku_Solver solver;
    Grid g1;
    fillGridWithED415(g1);
    Grid g2 = g1;

    // Gleichheit
    assert(solver.compareGridsLex(g1, g2) == 0);

    // g2 kleiner machen (letztes Element verringern)
    // g1[80] ist 3. Wir setzen g2[80] auf 1.
    g2[80] = 1; 
    // g1 ist jetzt größer als g2 -> return 1
    assert(solver.compareGridsLex(g1, g2) == 1);
    // g2 ist kleiner als g1 -> return -1
    assert(solver.compareGridsLex(g2, g1) == -1);

    std::cout << "OK" << std::endl;
}

int main() {
    std::cout << "=== Starte Unit Tests mit Real-World Grid (ED 415) ===" << std::endl;
    
    test_extractBand();
    test_extractStack();
    test_transposeGrid();
    test_relabelGrid();
    test_relabelBand();
    test_compareGridsLex();
    
    // getBandID Test lassen wir generisch/mocked, da wir die riesige Map nicht laden

    std::cout << "=== Alle Tests erfolgreich bestanden! ===" << std::endl;
    return 0;
}