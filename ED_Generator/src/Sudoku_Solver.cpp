#include "Sudoku_Solver.hpp"
#include "First_Band_Generator.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <cstring>
#include <omp.h>

namespace {
    const int PERMS_3[6][3] = {
        {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
    };
    const int BAND_OFFSETS[3] = {0, 27, 54};
}

// ==========================================
// Implementation Sudoku_Solver
// ==========================================

Sudoku_Solver::Sudoku_Solver() {
    for (int i = 0; i < 81; ++i) {
        box_indices[i] = (i / 27) * 3 + ((i % 9) / 3);
    }
}

void Sudoku_Solver::init() {
    canonical_vector.reserve(416);
    raw_to_id_map.reserve(2612736);
    
    First_Band_Generator generator; 
    generator.generateAndPopulate(raw_to_id_map, canonical_vector);

    std::cout << "INIT: " << canonical_vector.size() << " Start-Baender geladen." << std::endl;
}

void Sudoku_Solver::generateAndSave() {
    long long global_total = 0;

    // Parallelize over the 416 canonical first bands.
    #pragma omp parallel for schedule(dynamic) reduction(+:global_total)
    for (int i = 0; i < static_cast<int>(canonical_vector.size()); ++i) {
        const Band& B1 = canonical_vector[i];
        
        std::stringstream ss;
        ss << "solutions_band_" << i << ".bin"; 
        std::string filename = ss.str();

        std::ofstream outfile(filename, std::ios::binary);
        if (!outfile) continue; // Fehlerbehandlung

        // Buffer für HDD Performance
        std::vector<char> buffer(1024 * 1024);
        outfile.rdbuf()->pubsetbuf(buffer.data(), buffer.size());

        // Grid initialisieren
        Grid grid;
        std::memset(grid.data(), 0, 81); //Alles nullen
        std::memcpy(grid.data(), B1.data(), 27); // Band 1 kopieren

        // --- CONSTRAINT SETUP ---
        // Wir müssen die Bitmasken für Zeilen 0-2, alle Spalten und Boxen 0-2 vorbereiten.
        uint16_t rows[9] = {0}, cols[9] = {0}, boxes[9] = {0};

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 9; ++c) {
                int val = grid[r * 9 + c]; // Wert 1-9
                if (val > 0) {
                    int bitIdx = val - 1; // 0-8
                    uint16_t bit = (1 << bitIdx);
                    
                    int b = (r / 3) * 3 + (c / 3); // Box Index
                    
                    rows[r] |= bit;
                    cols[c] |= bit;
                    boxes[b] |= bit;
                }
            }
        }

        // Starte Solver bei Index 27 (Anfang Zeile 3)
        // Übergebe Constraints per Pointer*
        long long local_count = solve(grid, 27, i, rows, cols, boxes, outfile);
        
        global_total += local_count;
        
        #pragma omp critical
        {
            std::cout << "Band " << i << " done. Found: " << local_count << std::endl;
        }
    }

    std::cout << "Total Essentially Different Grids Saved: " << global_total << std::endl;
}

#define LSB(x) ((x) & -(x)) // Least Significant Bit
#define COUNT_BITS(x) __builtin_popcount(x)
#define GET_INDEX(x) __builtin_ctz(x)

//Backtracking Solver
long long Sudoku_Solver::solve(Grid& g, int cellIdx, int band1Idx, uint16_t* rows, uint16_t* cols, uint16_t* boxes, std::ofstream& outfile) const {
    
        // Wenn Band 2 komplett gefüllt.
        // PRUNING: Ist Band 2 "kleiner" als Band 1? Wenn ja -> abbrechen.
    if (cellIdx == 54) {
        Band b2;
        extractBand(g, 1, b2); // Band 1 (Index 1) extrahieren
        if(getBandID(b2)<band1Idx) return 0; //Da Band 2 minimaler ist als Band 1 kann das Grid nicht minimal sein
    }

    // --- Wenn GRID FERTIG (Index 81) ---
    if (cellIdx == 81) {
        // PRUNING: Ist Band 3 kleiner als Band 1 oder 2?
        Band b3;
        Band b2;
        extractBand(g, 2, b3);
        extractBand(g, 1, b2);
        if (getBandID(b3) < band1Idx) return 0; // Prunen
        if (getBandID(b3) < getBandID(b2)) return 0; //Prunen
        

        // FINALER CHECK: Ist das Grid minimal gegen alle Symmetrien?
        if (checkIsMinimal(g)) {
            // Speichern (Binär: 81 Bytes)
            outfile.write(reinterpret_cast<const char*>(g.data()), 81);
            return 1; 
        }
        return 0;
    }

    //REKURSION
    int r = cellIdx / 9;
    int c = cellIdx % 9;
    int b = (r / 3) * 3 + (c / 3);

    // Kandidaten berechnen: Was ist in Row, Col und Box NICHT vorhanden?
    // Maske invertieren und auf 9 Bits beschränken (0x1FF)
    uint16_t constraints = rows[r] | cols[c] | boxes[b];
    uint16_t candidates = (~constraints) & 0x1FF;

    long long foundCount = 0;

    while (candidates) {
        uint16_t bit = LSB(candidates); // Nimm das niedrigste Bit
        int val = GET_INDEX(bit);       // 0..8 (für Zahlen 1..9)
        
        // Setze Wert im Grid (+1 da 1-basiert)
        g[cellIdx] = val + 1;

        // Update Constraints
        rows[r] |= bit;
        cols[c] |= bit;
        boxes[b] |= bit;

        // Recurse
        foundCount += solve(g, cellIdx + 1, band1Idx, rows, cols, boxes, outfile);

        // Backtrack (Constraints zurücksetzen)
        rows[r] &= ~bit;
        cols[c] &= ~bit;
        boxes[b] &= ~bit;
        
        // Bit aus Kandidaten entfernen
        candidates &= ~bit; 
    }
    
    // Zelle zurücksetzen (für Sauberkeit, bei Array-Overwrite nicht zwingend, aber gut für Debug)
    g[cellIdx] = 0; 
    
    return foundCount;
}

// Um geziel ein Band eines Grids zu extrahieren
//Start index Band 1 : 0
//Start index Band 2 : 27
//Start index Band 3 : 54
// bandIdx muss zwischen 0 und 2 sein
inline void Sudoku_Solver::extractBand(const Grid& g, int bandIdx, Band& out) const {
    if(bandIdx < 0 || bandIdx > 2) return;
    std::memcpy(out.data(), g.data() + BAND_OFFSETS[bandIdx], 27);
}


//Vergleicht 2 Grids Lexikographisch 
inline int Sudoku_Solver::compareGridsLex(const Grid& a, const Grid& b) const {
    for (int i = 0; i < 81; ++i) {
        if (a[i] < b[i]) return -1;
        if (a[i] > b[i]) return 1;
    }
    return 0;
}

//Relabel ein Grid sodass Zeile 1 = 123456789
inline void Sudoku_Solver::relabelGrid(const Grid& g, Grid& out) const{
    uint8_t map[10]; 

    // Map aufbauen anhand der ersten Zeile (Index 0-8).
    for (int i = 0; i < 9; ++i) {
        uint8_t val = g[i];
        map[val] = i + 1;  // Der Wert 'val' wird zur Ziffer (i+1)
        out[i]   = i + 1;  // Die erste Zeile wird immer 1..9
    }

    // Den Rest des Grids (Index 9-80) mit der fertigen Map übersetzen.
    for (int i = 9; i < 81; ++i) {
        out[i] = map[g[i]];
    }
}

//Spiegelt ein Grid an der diagonalen
inline void transposeGrid(const Grid& g, Grid& out) {
    for (int r = 0; r < 9; ++r) {
        const uint8_t* src = g.data() + r * 9;
        out[r]      = src[0]; out[r + 9]  = src[1]; out[r + 18] = src[2];
        out[r + 27] = src[3]; out[r + 36] = src[4]; out[r + 45] = src[5];
        out[r + 54] = src[6]; out[r + 63] = src[7]; out[r + 72] = src[8];
    }
}
//Relabeled ein Band auf die Standard Form
Band Sudoku_Solver::relabelBand(const Band& input) const {
    std::array<uint8_t, 10> map = {0};
    Band output;
    for(int i=0; i<9; ++i) map[input[i]] = i + 1;
    for(int i=0; i<27; ++i) output[i] = map[input[i]];
    return output;
}

//Get Band ID für minimal Check und zum prunen
int Sudoku_Solver::getBandID(Band b) const {
    Band relabeled_band=relabelBand(b);
    auto it = raw_to_id_map.find(relabeled_band);
    if (it != raw_to_id_map.end()) {
        return it->second;
    }
    return -1;
}

//Vergleicht 2 Bands erst per Index danach lexikographisch wenn gleicher Index
//-1 wenn a<b
//0 wenn a=b
//1 wenn a>b
int Sudoku_Solver::compareBands(const Band& a,const Band& b) const{

   if(getBandID(a)<getBandID(b)) return -1;
   
   if(getBandID(a)>getBandID(b)) return 1;
   
    //Vergleicht 2 Grids Lexikographisch    
    Band relabeled_a=relabelBand(a);
    Band relabeled_b=relabelBand(b);

    for (int i = 0; i < 27; ++i) {
        if (relabeled_a[i] < relabeled_b[i]) return -1;
        if (relabeled_a[i] > relabeled_b[i]) return 1;
    }
    return 0;
}


bool Sudoku_Solver::checkIsMinimal(const Grid& baseGrid) const {
    Grid workGrid;     // Das Grid, von dem wir lesen (entweder base oder transposed)
    Grid permGrid;     // Das permutierte Grid
    Grid relabeled;    // Das umbenannte Grid

    Band b1,b2,b3;

    extractBand(baseGrid,0,b1);
    extractBand(baseGrid,1,b2);
    extractBand(baseGrid,2,b3);

    // 2. PRÜFEN AUF SORTIERUNG (b1 <= b2 <= b3)
    // Pruning wenn eine condition stimmt wissen wir das Grid kann nicht minimal sein
    
    // Ist Band 1 größer als Band 2? -> Nicht minimal.
    if (compareBands(b1, b2) > 0) return false; 
    
    // Ist Band 2 größer als Band 3? -> Nicht minimal.
    if (compareBands(b2, b3) > 0) return false; 
    
    // 1. Äußerste Schleife: Transposition (2 Iterationen)
    for (int tr = 0; tr < 2; ++tr) {
        // Setup Source: Entweder Original oder Transponiert
        if (tr == 0) {
            std::memcpy(workGrid.data(), baseGrid.data(), 81); // Oder sizeof(Grid)
        } else {
            // Hilfsfunktion zum Transponieren
            transposeGrid(baseGrid, workGrid); 
        }

        // 2. Band Permutationen (6 Iterationen)
        for (int bp = 0; bp < 6; bp++) {
            const int* bandP = PERMS_3[bp];

            // 3. Zeilen Permutationen innerhalb der Bänder (6^3 = 216 Iterationen)
            for (int rp1 = 0; rp1 < 6; rp1++) {
            for (int rp2 = 0; rp2 < 6; rp2++) {
            for (int rp3 = 0; rp3 < 6; rp3++) {
                
                // Array der Zeilen-Permutationen für Zugriff vorbereiten
                const int* rowPerms[3] = { PERMS_3[rp1], PERMS_3[rp2], PERMS_3[rp3] };

                // 4. Stack Permutationen (6 Iterationen)
                for (int sp = 0; sp < 6; ++sp) {
                    const int* stackP = PERMS_3[sp];

                    // Stack-Map vorbereiten (welcher Ziel-Stack holt von welchem Quell-Stack)
                    int stackMap[3];
                    for(int s=0; s<3; ++s) stackMap[s] = stackP[s] * 3;

                    // 5. Spalten Permutationen innerhalb der Stacks (6^3 = 216 Iterationen)
                    for (int cp1 = 0; cp1 < 6; cp1++) {
                    for (int cp2 = 0; cp2 < 6; cp2++) {
                    for (int cp3 = 0; cp3 < 6; cp3++) {

                        const int* colPerms[3] = { PERMS_3[cp1], PERMS_3[cp2], PERMS_3[cp3] };

                        // --- KERN DER KOPIER-LOGIK ---
                        
                        // Performance-Optimierung: Wir füllen erst nur die erste Zeile!
                        // Wenn die erste Zeile (nach Relabeling) schon größer ist als baseGrid,
                        // können wir uns die restlichen 80 Zellen sparen.
                        
                        // Diese Optimierung erfordert, dass dein 'relabelGrid' auch
                        // partiell arbeiten kann oder du implementierst hier einen Quick-Check.
                        // Der Einfachheit halber hier der Code für das VOLLE Grid,
                        // aber für Speed solltest du hier zuerst Zeile 0 prüfen.

                        for (int r = 0; r < 9; ++r) {
                            int r_band = r / 3;
                            int r_in_band = r % 3;

                            // Quell-Zeile berechnen:
                            // 1. Welches Band nutzen wir? -> bandP[r_band]
                            // 2. Welche Zeile IN diesem Band? -> rowPerms[QuellBand][r_in_band]
                            int src_band = bandP[r_band];
                            int src_row_in_band = rowPerms[src_band][r_in_band];
                            int src_row = src_band * 3 + src_row_in_band;

                            int src_row_offset = src_row * 9;
                            int dst_row_offset = r * 9;

                            // Spalten kopieren (Stack + Spalten Permutation)
                            for (int s = 0; s < 3; ++s) {
                                int src_stack = stackP[s];
                                const int* c_perm = colPerms[src_stack]; // Permutation für diesen Quell-Stack
                                
                                int src_base = src_row_offset + (src_stack * 3);
                                int dst_base = dst_row_offset + (s * 3);

                                permGrid[dst_base + 0] = workGrid[src_base + c_perm[0]];
                                permGrid[dst_base + 1] = workGrid[src_base + c_perm[1]];
                                permGrid[dst_base + 2] = workGrid[src_base + c_perm[2]];
                            }
                        }

                        // --- VERGLEICH ---
                        
                        // Wenn wir genau die Identität erwischt haben (alles 0), überspringen
                        // (Oder zulassen, resultiert in compare == 0)
                        
                        // Grid normalisieren (Kanonische Form der Zahlen 1-9 finden)
                        relabelGrid(permGrid, relabeled);

                        // Wenn das gefundene Grid KLEINER ist als unser baseGrid,
                        // dann ist baseGrid NICHT das minimale Grid. Abbrechen.
                        if (compareGridsLex(relabeled, baseGrid) < 0) {
                            return false; 
                        }

                    } // End CP3
                    } // End CP2
                    } // End CP1
                } // End SP
            } // End RP3
            } // End RP2
            } // End RP1
        } // End BP
    } // End Transpose

    return true; // Keine kleinere Variante gefunden -> Grid ist minimal.
}


