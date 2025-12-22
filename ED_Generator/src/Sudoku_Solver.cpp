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

    inline void writePacked(std::ofstream& out, const Grid& g) {
    char temp[41];
    for(int i=0; i<40; ++i) {
        // High Nibble: Gerade Indizes (0, 2, 4...)
        // Low Nibble: Ungerade Indizes (1, 3, 5...)
        temp[i] = (g[2*i] << 4) | (g[2*i+1] & 0x0F);
    }
    // Das allerletzte Element (Index 80) kommt ins 41. Byte
    temp[40] = (g[80] << 4);
    
    out.write(temp, 41);
}

}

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

// Holt einen vertikalen Stack als Band aus dem Grid (transponiert)
inline void Sudoku_Solver::extractStack(const Grid& g, int stackIdx, Band& out) const {
    int col_start = stackIdx * 3;
    
    // Wir wollen Stack-Spalte 0 in Band-Zeile 0 schreiben
    // Stack-Spalte 1 in Band-Zeile 1
    // Stack-Spalte 2 in Band-Zeile 2
    
    // Band Zeile 0 (Indizes 0-8 im out array) = Original Spalte col_start
    for(int r=0; r<9; ++r) {
        out[r] = g[r*9 + col_start]; 
    }

    // Band Zeile 1 (Indizes 9-17 im out array) = Original Spalte col_start + 1
    for(int r=0; r<9; ++r) {
        out[9 + r] = g[r*9 + col_start + 1]; 
    }

    // Band Zeile 2 (Indizes 18-26 im out array) = Original Spalte col_start + 2
    for(int r=0; r<9; ++r) {
        out[18 + r] = g[r*9 + col_start + 2]; 
    }
}

#define LSB(x) ((x) & -(x)) // Least Significant Bit
#define COUNT_BITS(x) __builtin_popcount(x)
#define GET_INDEX(x) __builtin_ctz(x)

//Backtracking Solver
long long Sudoku_Solver::solve(Grid& g, int cellIdx, int band1Idx, uint16_t* rows, uint16_t* cols, uint16_t* boxes, std::ofstream& outfile) const {
    
    // --- Pruning nach Band 2 ---
    if (cellIdx == 54) {
        Band b2;
        extractBand(g, 1, b2);
        // Da wir sortiert haben: ID < ID bedeutet Band < Band.
        if(getBandID(b2) < band1Idx) return 0; 
    }

    // --- Grid fertig ---
    if (cellIdx == 81) {
        Band b3;
        Band b2;
        
        extractBand(g,1,b2);
        extractBand(g,2,b3);
        int id_b2=getBandID(b2);
        int id_b3=getBandID(b3);
        // Pruning Band 3 
        if (b3 < b2 )  return 0;
       

        // Transposition Check 
        Band s;
        // Stack 1
        extractStack(g, 0, s);
        int id_s1 = getBandID(s);
        if (id_s1 < band1Idx) return 0; // Transponiert < Original -> weg damit

        // Stack 2
        extractStack(g, 1, s);
        int id_s2 = getBandID(s);
        if (id_s2 < band1Idx) return 0;
        // Stack 3
        extractStack(g, 2, s);
        int id_s3 = getBandID(s);
        if (id_s3 < band1Idx) return 0;

        if(band1Idx==id_b2 || band1Idx==id_b3 || band1Idx==id_s1 || band1Idx==id_s2 || band1Idx==id_s3) {
           if (checkIsMinimal(g,band1Idx,id_b2,id_b3,id_s1,id_s2,id_s3)) {
            writePacked(outfile, g);
            return 1; 
          }
        }
        else{
            if(checkIsMinimalPartial(g)){
            writePacked(outfile, g);
            return 1;   
            }
        }
    }

    int r = cellIdx / 9;
    int c = cellIdx % 9;
    int b = box_indices[cellIdx];

    uint16_t constraints = rows[r] | cols[c] | boxes[b];
    uint16_t candidates = (~constraints) & 0x1FF;

    // Col 0 Optimierung row 3,4,5 müssen wachsen bzw col[0]row[3]<col[0]row[4]<col[0]row[5]
    // Col 0 Optimierung row 6,7,8 müssen wachsen bzw col[0]row[6]<col[0]row[7]<col[0]row[8]
    //So werden Zeilen Permutationen in unserem BaseGrid eliminiert
    if (c == 0 && r > 2 && r != 3 && r != 6) { 
        int prevVal = g[cellIdx - 9]; 
        if (prevVal > 0) {
            uint16_t greaterMask = ~((1 << prevVal) - 1);
            candidates &= greaterMask;
        }
    }

    long long count = 0;
    while (candidates) {
        uint16_t bit = candidates & -candidates; // LSB optimiert
        int val = __builtin_ctz(bit); // Count Trailing Zeros -> Index
        candidates ^= bit; // Bit entfernen

        g[cellIdx] = val + 1;
        rows[r] |= bit; cols[c] |= bit; boxes[b] |= bit;

        count += solve(g, cellIdx + 1, band1Idx, rows, cols, boxes, outfile);

        rows[r] &= ~bit; cols[c] &= ~bit; boxes[b] &= ~bit;
    }
    g[cellIdx] = 0;
    return count;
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
//-1 wenn a<b
//0 wenn a=b
//1 wenn a>b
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
    for (int i = 0; i < 81; ++i) {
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
inline int Sudoku_Solver::getBandID(const Band& b) const {
    // Fast Relabeling inline
   Band rb=relabelBand(b);
    // Lookup
    auto it = raw_to_id_map.find(rb);
    if (it != raw_to_id_map.end()) return it->second;
    return 9999; // Fallback, sollte nicht passieren bei vollständigen Bändern
}

//Vergleicht 2 Bands oder Stacks erst per Index danach lexikographisch wenn gleicher Index
//-1 wenn a<b
//0 wenn a=b
//1 wenn a>b
int Sudoku_Solver::compareBands(const Band& a,const Band& b) const{

   if(getBandID(a)<getBandID(b)) return -1;
   
   if(getBandID(a)>getBandID(b)) return 1;
   
    //Vergleicht 2 Grids Lexikographisch    
    Band relabeled_a=relabelBand(a);
    Band relabeled_b=relabelBand(b);

    for (int i = 9; i < 27; ++i) {
        if (relabeled_a[i] < relabeled_b[i]) return -1;
        if (relabeled_a[i] > relabeled_b[i]) return 1;
    }
    return 0;
}


bool Sudoku_Solver::checkIsMinimal(const Grid& baseGrid, int id_b1, int id_b2, int id_b3, int id_s1, int id_s2, int id_s3) const {
    Grid workGrid;
    // workGrid muss nicht genullt werden, da wir es eh überschreiben
    
    Grid permGrid;
    Grid relabeled;

    // Arrays für schnellen Zugriff in der Schleife
    const int bandIDs[3] = { id_b1, id_b2, id_b3 };
    const int stackIDs[3] = { id_s1, id_s2, id_s3 };

    // Phase 0: Original (nutzt bandIDs)
    // Phase 1: Transponiert (nutzt stackIDs)
    for(int phase = 0; phase < 2; ++phase) {
        
        // --- PRUNING PHASE 1 (Transposition) ---
        if (phase == 1) {
            // Wenn alle Stacks größer sind als Band 1, kann die Transposition
            // niemals lexikographisch kleiner sein (da Band 1 das Minimum ist).
            // Wir überspringen die komplette Phase 1!
            if (id_s1 > id_b1 && id_s2 > id_b1 && id_s3 > id_b1) continue;
            
            transposeGrid(baseGrid, workGrid);
        } else {
            // Phase 0: Kopie des Originals
            std::memcpy(workGrid.data(), baseGrid.data(), 81);
        }

        // Pointer auf die aktuell relevanten IDs (Bänder oder Stacks)
        const int* currentIDs = (phase == 0) ? bandIDs : stackIDs;

        // --- BAND PERMUTATION LOOP ---
        for (int bp = 0; bp < 6; bp++) {
            const int* bandP = PERMS_3[bp];

            // --- ID PRUNING ---
            // Wir prüfen: Welches Band landet durch diese Permutation oben (Index 0)?
            int new_top_idx = bandP[0];
            int id_new_top  = currentIDs[new_top_idx];

            // Wenn das neue obere Band eine größere ID hat als unser Referenz-Band 1,
            // dann ist das Ergebnis garantiert lexikographisch größer. Skip!
            if (id_new_top > id_b1) continue;

            // --- ROW PERMUTATION LOOPS ---
            for (int rp1 = 0; rp1 < 6; rp1++) {
                
                // Optimierung: Wenn das Band an Position 0 unser originales Band 1 ist (Identity),
                // dann ist rp1 > 0 sinnlos, da Zeile 1 fixiert ist (1..9).
                // Das gilt nur, wenn wir NICHT getauscht haben (also new_top_idx == 0).
                // (Prüfung auf bp==0 reicht meistens, ist sicherer)
                if (phase == 0 && bp == 0 && rp1 > 0) continue;

                for (int rp2 = 0; rp2 < 6; rp2++) {
                   // Gleiche Logik: Wenn wir im Original sind und nix tauschen, ist rp > 0 sinnlos,
                   // da das Backtracking schon sortiert. Aber sicherheitshalber lassen wir es oft drin.
                   // Die aggressivste Optimierung wäre:
                   if (phase == 0 && bp == 0 && rp2 > 0) continue; 

                   for (int rp3 = 0; rp3 < 6; rp3++) {
                    if (phase == 0 && bp == 0 && rp3 > 0) continue;

                    const int* rowPerms[3] = { PERMS_3[rp1], PERMS_3[rp2], PERMS_3[rp3] };
                    
                    // --- STACK PERMUTATION LOOP ---
                    for (int sp = 0; sp < 6; ++sp) {
                        const int* stackP = PERMS_3[sp];
                        
                        // --- COL PERMUTATION LOOPS ---
                        for (int cp1 = 0; cp1 < 6; cp1++) {
                        for (int cp2 = 0; cp2 < 6; cp2++) {
                        for (int cp3 = 0; cp3 < 6; cp3++) {
                            
                            // Identity-Check sparen (Vergleich mit sich selbst)
                            if(phase==0 && bp==0 && rp1==0 && rp2==0 && rp3==0 && 
                               sp==0 && cp1==0 && cp2==0 && cp3==0) continue;

                            const int* colPerms[3] = { PERMS_3[cp1], PERMS_3[cp2], PERMS_3[cp3] };
                            
                            // Permutation anwenden
                            // Da wir wissen, dass bandP[r/3] das Zielband bestimmt:
                            for (int r = 0; r < 9; ++r) {
                                int src_band = bandP[r / 3];
                                int src_row_in_band = rowPerms[src_band][r % 3];
                                int src_row = src_band * 3 + src_row_in_band; // Absolute Quell-Zeile
                                
                                int src_base = src_row * 9;
                                int dst_base = r * 9;

                                for (int s = 0; s < 3; ++s) {
                                    int src_stack = stackP[s];
                                    int s_base = src_base + src_stack * 3;
                                    const int* cp = colPerms[src_stack];
                                    
                                    permGrid[dst_base + s*3 + 0] = workGrid[s_base + cp[0]];
                                    permGrid[dst_base + s*3 + 1] = workGrid[s_base + cp[1]];
                                    permGrid[dst_base + s*3 + 2] = workGrid[s_base + cp[2]];
                                }
                            } 
                            relabelGrid(permGrid, relabeled);
                            if (compareGridsLex(relabeled, baseGrid) < 0) return false;
                        }
                        }
                        }
                    }
                }
            }
            }
        }
    }
    return true;
}

//Für Grids wo Band1<Band2<Band3 
bool Sudoku_Solver::checkIsMinimalPartial(const Grid& baseGrid) const {
    Grid permGrid;
    Grid relabeled;

    // 1. Stack Permutationen (6 Iterationen)
    // Wir müssen prüfen, ob Stack-Tausch ein kleineres Gitter erzeugt
    // (außer wir erzwingen auch ID(S1) < ID(S2) < ID(S3), was aber schwierig ist).
    for (int sp = 0; sp < 6; ++sp) {
        const int* stackP = PERMS_3[sp];

        // 2. Row Permutationen für Band 2 (6 Iterationen)
        for (int rp2 = 0; rp2 < 6; rp2++) {
            
            // 3. Row Permutationen für Band 3 (6 Iterationen)
            for (int rp3 = 0; rp3 < 6; rp3++) {
                
                // Array für Row-Perms zusammenbauen (Band 1 ist fix -> Index 0)
                const int* rowPerms[3] = { PERMS_3[0], PERMS_3[rp2], PERMS_3[rp3] };

                // 4. Column Permutationen (6^3 = 216 Iterationen)
                for (int cp1 = 0; cp1 < 6; cp1++) {
                for (int cp2 = 0; cp2 < 6; cp2++) {
                for (int cp3 = 0; cp3 < 6; cp3++) {
                    
                    // Optimierung: Wenn wir GAR NICHTS tauschen (alles Identity),
                    // vergleichen wir das Gitter mit sich selbst. Das können wir skippen.
                    if (sp==0 && rp2==0 && rp3==0 && cp1==0 && cp2==0 && cp3==0) continue;

                    const int* colPerms[3] = { PERMS_3[cp1], PERMS_3[cp2], PERMS_3[cp3] };

                    // Permutation anwenden
                    // Da bp=0 (Kein Bandtausch), ist src_band = r/3
                    for (int r = 0; r < 9; ++r) {
                        int band = r / 3;
                        int src_row_in_band = rowPerms[band][r % 3];
                        int src_row = band * 3 + src_row_in_band;
                        
                        int src_base = src_row * 9;
                        int dst_base = r * 9;

                        for (int s = 0; s < 3; ++s) {
                            int src_stack = stackP[s]; // Stack-Tausch
                            int s_base = src_base + src_stack * 3;
                            const int* cp = colPerms[src_stack]; // Spalten-Tausch des Quell-Stacks
                            
                            permGrid[dst_base + s*3 + 0] = baseGrid[s_base + cp[0]];
                            permGrid[dst_base + s*3 + 1] = baseGrid[s_base + cp[1]];
                            permGrid[dst_base + s*3 + 2] = baseGrid[s_base + cp[2]];
                        }
                    }

                    relabelGrid(permGrid, relabeled);

                    if (compareGridsLex(relabeled, baseGrid) < 0) return false;
                }
                }
                }
            }
        }
    }
    return true;
}



