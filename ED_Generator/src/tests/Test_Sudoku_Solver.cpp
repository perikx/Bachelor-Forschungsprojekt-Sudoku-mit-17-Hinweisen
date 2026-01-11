#include <iostream>
#include <cassert>
#include <cstring>
#include <vector>
#include <array>
#include <algorithm>
#include <iomanip>


#define private public
#include "../Sudoku_Solver.hpp"
#undef private

const int TEST_PERMS_3[6][3] = {
    {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
};


// Das spezifische ED Grid 415
void fillGridWithED415(Grid& g) {
    const uint8_t data[81] = {
        1,2,3, 4,5,6, 7,8,9,
        4,5,7, 8,9,3, 6,1,2,
        9,8,6, 2,1,7, 3,5,4,
        2,7,4, 5,3,8, 1,9,6,
        5,3,1, 9,6,4, 8,2,7,
        6,9,8, 7,2,1, 4,3,5,
        3,4,2, 6,8,5, 9,7,1,
        7,1,5, 3,4,9, 2,6,8,
        8,6,9, 1,7,2, 5,4,3
    };
    std::memcpy(g.data(), data, 81);
}

void fillGridWithED368(Grid& g) {
    const uint8_t data[81] = {
        1,2,3, 4,5,6, 7,8,9,
        4,5,7, 2,8,9, 6,1,3,
        8,6,9, 7,3,1, 2,5,4,
        2,3,1, 5,6,4, 8,9,7,
        5,8,6, 9,7,3, 4,2,1,
        9,7,4, 1,2,8, 3,6,5,
        3,1,2, 6,4,5, 9,7,8,
        6,9,8, 3,1,7, 5,4,2,
        7,4,5, 8,9,2, 1,3,6
    };
    std::memcpy(g.data(), data, 81);
}

void fillGridWithED400(Grid& g) {
    const uint8_t data[81] = {
        1,2,3, 4,5,6, 7,8,9,
        4,5,7, 3,8,9, 6,1,2,
        8,9,6, 1,7,2, 3,5,4,
        2,3,1, 5,6,4, 9,7,8,
        6,4,9, 8,1,7, 5,2,3,
        7,8,5, 2,9,3, 1,4,6,
        3,1,2, 6,4,5, 8,9,7,
        5,7,4, 9,3,8, 2,6,1,
        9,6,8, 7,2,1, 4,3,5
    };
    std::memcpy(g.data(), data, 81);
}

// --- BESTEHENDE TESTS ---

void test_extractBand() {
    std::cout << "[Test] extractBand (Real Grid)... ";
    Sudoku_Solver solver;
    Grid g;
    fillGridWithED415(g);

    Band b0, b1, b2;
    solver.extractBand(g, 0, b0);
    solver.extractBand(g, 1, b1);
    solver.extractBand(g, 2, b2);

    assert(b0[0] == 1); 
    assert(b0[9] == 4); 
    assert(b0[18] == 9); 
    
    assert(b1[0] == 2); 
    assert(b1[1] == 7); 
    assert(b1[26] == 5); 

    std::cout << "OK" << std::endl;
}

void test_extractStack() {
    std::cout << "[Test] extractStack (Transposition Logic)... ";
    Sudoku_Solver solver;
    Grid g;
    fillGridWithED415(g);

    Band s0;
    solver.extractStack(g, 0, s0);

    const uint8_t col0_expected[] = {1,4,9,2,5,6,3,7,8};
    for(int r=0; r<9; ++r) assert(s0[r] == col0_expected[r]);

    const uint8_t col1_expected[] = {2,5,8,7,3,9,4,1,6};
    for(int r=0; r<9; ++r) assert(s0[9+r] == col1_expected[r]);

    std::cout << "OK" << std::endl;
}

void test_transposeGrid() {
    std::cout << "[Test] transposeGrid... ";
    Grid g, t;
    fillGridWithED415(g);
    Sudoku_Solver::transposeGrid(g, t);
    assert(g[9] == 4); assert(t[1] == 4);
    assert(g[8] == 9); assert(t[72] == 9);
    assert(g[72] == 8); assert(t[8] == 8);
    std::cout << "OK" << std::endl;
}

void test_relabelBand() {
    std::cout << "[Test] relabelBand... ";
    Sudoku_Solver solver;
    Grid g;
    fillGridWithED415(g);
    
    Band b1;
    solver.extractBand(g, 1, b1);
    Band out = solver.relabelBand(b1);

    for(int i=0; i<9; ++i) assert(out[i] == i+1);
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
    
    Grid base415, base368;
    fillGridWithED415(base415);
    fillGridWithED368(base368);

    Grid perm415 = base415;
    swapSymbols(perm415, 1, 2); 
    assert(solver.compareGrids(perm415, base415) == 0);

    Grid perm368 = base368;
    swapSymbols(perm368, 3, 9);
    assert(solver.compareGrids(perm368, base368) == 0);

    Grid smaller = perm415; 
    smaller[9] = 2; 
    assert(solver.compareGrids(smaller, base415) == -1);

    Grid larger = perm415;
    larger[9] = 8;
    assert(solver.compareGrids(larger, base415) == 1);

    std::cout << "OK" << std::endl;
}

//Wurde gefixt
/*
//  Für BAND 392 weil zu viele Grids bzw 3 statt 2
// Hilfsfunktion: Normalisiert ein Grid (Relabeling), sodass Zeile 0 = 1 2 3 ... 9 ist.
void normalizeGridForTest(const Grid& input, Grid& output) {
    uint8_t map[11] = {0}; // + Buffer sicherheitshalber
    for (int i = 0; i < 9; ++i) {
        map[input[i]] = i + 1;
    }
    for (int i = 0; i < 81; ++i) {
        output[i] = map[input[i]];
    }
}

void Test_Symmetry_392() {
    std::cout << "\n========================================\n";
    std::cout << "   START SYMMETRY REDUCTION TEST (BAND 392)\n";
    std::cout << "========================================\n";

    // 1. Die 3 Grids definieren
    std::vector<Grid> grids(3);

    // Grid #1 (Startwert 245)
    uint8_t g1[] = {
        1,2,3,4,5,6,7,8,9, 4,5,7,2,8,9,6,3,1, 9,6,8,1,3,7,2,5,4,
        2,4,5,9,1,8,3,7,6, 6,3,1,5,7,4,9,2,8, 7,8,9,6,2,3,4,1,5,
        3,1,4,8,6,2,5,9,7, 5,7,6,3,9,1,8,4,2, 8,9,2,7,4,5,1,6,3
    };
    std::memcpy(grids[0].data(), g1, 81);

    // Grid #2 (Startwert 289)
    uint8_t g2[] = {
        1,2,3,4,5,6,7,8,9, 4,5,7,2,8,9,6,3,1, 9,6,8,1,3,7,2,5,4,
        2,8,9,3,6,1,5,4,7, 3,4,5,9,7,8,1,6,2, 7,1,6,5,2,4,8,9,3,
        5,3,1,6,9,2,4,7,8, 6,7,4,8,1,3,9,2,5, 8,9,2,7,4,5,3,1,6
    };
    std::memcpy(grids[1].data(), g2, 81);

    // Grid #3 (Startwert 295 - VERMUTLICHES DUPLIKAT)
    uint8_t g3[] = {
        1,2,3,4,5,6,7,8,9, 4,5,7,2,8,9,6,3,1, 9,6,8,1,3,7,2,5,4,
        2,9,5,7,1,3,4,6,8, 7,3,6,8,9,4,5,1,2, 8,4,1,5,6,2,3,9,7,
        3,1,2,9,7,5,8,4,6, 5,8,4,6,2,1,9,7,3, 6,7,9,3,4,8,1,2,5
    };
    std::memcpy(grids[2].data(), g3, 81);

    Grid workGrid;
    Grid permGrid;
    Grid normalizedGrid;

    // Vergleiche jedes Grid mit jedem anderen 
    for (int src = 0; src < 3; ++src) {
        for (int dst = 0; dst < 3; ++dst) {
            if (src == dst) continue; 

            std::cout << "Checking: Can Grid #" << src+1 << " be transformed into Grid #" << dst+1 << "? ... ";
            bool found = false;

            
            for(int phase = 0; phase < 2; ++phase) {
                if(found) break;

               
                if (phase == 1) Sudoku_Solver::transposeGrid(grids[src], workGrid);
                else std::memcpy(workGrid.data(), grids[src].data(), 81);

                for (int bp = 0; bp < 6; bp++) {
                    const int* bandP = TEST_PERMS_3[bp];
                    
                    for (int rp1 = 0; rp1 < 6; rp1++) {
                    for (int rp2 = 0; rp2 < 6; rp2++) {
                    for (int rp3 = 0; rp3 < 6; rp3++) {
                        const int* rowPerms[3] = { TEST_PERMS_3[rp1], TEST_PERMS_3[rp2], TEST_PERMS_3[rp3] };

                        for (int sp = 0; sp < 6; ++sp) {
                            const int* stackP = TEST_PERMS_3[sp];
                            for (int cp1 = 0; cp1 < 6; cp1++) {
                            for (int cp2 = 0; cp2 < 6; cp2++) {
                            for (int cp3 = 0; cp3 < 6; cp3++) {
                                
                                const int* colPerms[3] = { TEST_PERMS_3[cp1], TEST_PERMS_3[cp2], TEST_PERMS_3[cp3] };

                               
                                for (int r = 0; r < 9; ++r) {
                                    int src_band = bandP[r / 3];
                                    int src_row = src_band * 3 + rowPerms[src_band][r % 3];
                                    const uint8_t* src_ptr = workGrid.data() + src_row * 9;
                                    uint8_t* dst_ptr = permGrid.data() + r * 9;

                                    for (int s = 0; s < 3; ++s) {
                                        int src_stack = stackP[s];
                                        const int* cp = colPerms[src_stack];
                                        const uint8_t* stack_src = src_ptr + src_stack * 3;
                                        dst_ptr[s*3 + 0] = stack_src[cp[0]];
                                        dst_ptr[s*3 + 1] = stack_src[cp[1]];
                                        dst_ptr[s*3 + 2] = stack_src[cp[2]];
                                    }
                                }

                                // NORMALISIEREN & VERGLEICHEN
                                normalizeGridForTest(permGrid, normalizedGrid);
                                
                                // Vergleich des gesamten Speicherblocks
                                if (std::memcmp(normalizedGrid.data(), grids[dst].data(), 81) == 0) {
                                    std::cout << "\n [!!!] MATCH FOUND! Grid #" << src+1 << " IS Grid #" << dst+1 << "\n";
                                    std::cout << "       Method: Phase=" << phase 
                                              << " BandP=" << bp 
                                              << " RowP={" << rp1 << "," << rp2 << "," << rp3 << "}"
                                              << " StackP=" << sp
                                              << " ColP={" << cp1 << "," << cp2 << "," << cp3 << "}\n";
                                    found = true;
                                    goto next_pair; 
                                }

                            }}}
                        }
                    }}}
                }
            }
            if(!found) std::cout << "No.\n";
            next_pair:;
        }
    }
    std::cout << "========================================\n\n";
}
*/

int main() {
    std::cout << "=== Starte Unit Tests mit echten Grids ===" << std::endl;
    
    // Bestehende Tests
    test_extractBand();
    test_extractStack();
    test_transposeGrid();
    test_relabelBand();
    test_compareGrids_WithPermutations();
    
    // Neuer Symmetrie-Test weil fehler in den Test dateien
    // Test_Symmetry_392();
    
    std::cout << "=== Alle Tests erfolgreich bestanden! ===" << std::endl;
    return 0;
}