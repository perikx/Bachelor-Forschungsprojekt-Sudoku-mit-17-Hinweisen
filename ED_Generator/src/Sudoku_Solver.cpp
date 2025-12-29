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
    // Permutationstabellen für Zeilen/Spalten innerhalb eines Bandes/Stacks (3! = 6 Möglichkeiten)
    const int PERMS_3[6][3] = {
        {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
    };
    // Start-Indizes der drei Bänder (Reihe 0, Reihe 3, Reihe 6)
    const int BAND_OFFSETS[3] = {0, 27, 54};

    /*
     * HELPER: writePacked
     * ------------------------------------------------------------------
     * Komprimiert das Gitter, um Speicherplatz zu sparen.
     * Ein Sudoku hat 81 Zahlen (1-9). Statt 81 Bytes zu nutzen, werden
     * je zwei Zahlen in ein Byte gepackt (4 Bit pro Zahl).
     * Ergebnis: 41 Bytes pro Lösung statt 81 Bytes.
     * Statt über 400GB an Grids zu speicher sind es nur ~220GB
     */
    inline void writePacked(Writer& writer, const Grid& g) {
        char temp[41];
        for(int i=0; i<40; ++i) {
            temp[i] = (g[2*i] << 4) | (g[2*i+1] & 0x0F);
        }
        temp[40] = (g[80] << 4);
        writer.write41(temp);
    }

}

/*
 * CONSTRUCTOR
 * Berechnet einmalig die Box-Zugehörigkeit für jede Zelle (0-80),
 * um Rechenzeit während des Lösens zu sparen.
 */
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

/*
 * METHODE: generateAndSave
 * ------------------------------------------------------------------
 * Hauptschleife des Programms.
 * Nutzt OpenMP (#pragma omp parallel for), um die 416 Bänder
 * parallel auf alle CPU-Kerne zu verteilen.
 * Jeder Thread bearbeitet 1 Band
 */
void Sudoku_Solver::generateAndSave() {
    long long global_total = 0;

    // Dynamische Verteilung (schedule dynamic), da Bänder extrem unterschiedlich
    // viel Arbeit verursachen (Band 0 ist schnell, Band 5 dauert ewig).
    // i kann angepasst werden für testing zb i=342 um die Testdaten in generate and Save zu generieren
    #pragma omp parallel for schedule(dynamic) reduction(+:global_total)
    for (int i = 0; i < static_cast<int>(canonical_vector.size()); ++i) {
        const Band& B1 = canonical_vector[i];
        
        std::stringstream ss;
        ss << "solutions_band_" << i << ".bin"; 
        std::string filename = ss.str();

        // 1. Create stream first
        std::ofstream outfile;
        
        // 2. Initialize Writer (allocates buffer)
        // Note: Writer destructor flushes automatically
        Writer writer(outfile);

        // 3. Open file
        outfile.open(filename, std::ios::binary);
        if (!outfile) continue;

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
        long long local_count = solve(grid, 27, i, rows, cols, boxes, writer);
        
        global_total += local_count;
        
        #pragma omp critical
        {
            std::cout << "Band " << i << " done. Found: " << local_count << std::endl;
        }
    }

    std::cout << "Total Essentially Different Grids Saved: " << global_total << std::endl;
}

// Holt einen vertikalen Stack als Band aus dem Grid (transponiert)
 void Sudoku_Solver::extractStack(const Grid& g, int stackIdx, Band& out) const {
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
//CPU instruktionen 
#define LSB(x) ((x) & -(x)) // Least Significant Bit
#define COUNT_BITS(x) __builtin_popcount(x)
#define GET_INDEX(x) __builtin_ctz(x)

/*
 * METHODE: solve
 * ------------------------------------------------------------------
 * Berechnet "candidates" (mögliche Zahlen) durch Bit-Operationen.
 * Iteriert NUR über gültige Kandidaten mittels LSB-Extraktion.
 *
 * Constraints:
 *  -ID vom Band 1 muss kleiner gleich ID vom allen Stacks und Bands sein
 *  -Col 0 Optimierung row 3,4,5 müssen wachsen
 *  -Col 0 Optimierung row 6,7,8 müssen wachsen
 * Parameter:
 * - cellIdx: Aktuelle Zelle (startet bei 27)
 * - band1Idx: ID des festen ersten Bandes (für Optimierungen)
 * - rows, cols, boxes: Bitmasken der belegten Zahlen
 *
 */
long long Sudoku_Solver::solve(Grid& g, int cellIdx, int band1Idx, uint16_t* rows, uint16_t* cols, uint16_t* boxes, Writer& writer) const {
    
    // --- Pruning nach Band 2 ---
    if (cellIdx == 54) {
        Band b2;
        extractBand(g, 1, b2);
        // Da wir sortiert haben: ID 2 < ID 1 bedeutet Band 2 < Band 1 bzw Grid kann mit Band 1 oben nicht minimal sein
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
        if(id_b3 < band1Idx )  return 0;
        if(compareBands(b2,b3)==1) return 0;
       

        // Transposition Check wenn s1/s2/s3<band1Idx dann kann grid nicht minimal sein
        Band s;
        // Stack 1
        extractStack(g, 0, s);
        int id_s1 = getBandID(s);
        if (id_s1 < band1Idx) return 0; // Transponiert < Original 

        // Stack 2
        extractStack(g, 1, s);
        int id_s2 = getBandID(s);
        if (id_s2 < band1Idx) return 0;
        // Stack 3
        extractStack(g, 2, s);
        int id_s3 = getBandID(s);
        if (id_s3 < band1Idx) return 0;

        if (checkIsMinimal(g,band1Idx,id_b2,id_b3,id_s1,id_s2,id_s3)) {
         writePacked(writer, g);
         return 1; 
        } 
    }

    int r = cellIdx / 9;
    int c = cellIdx % 9;
    int b = box_indices[cellIdx];

    //Bit Operationen stat Backtracking für bessere Laufzeit.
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

        count += solve(g, cellIdx + 1, band1Idx, rows, cols, boxes, writer);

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
 void Sudoku_Solver::extractBand(const Grid& g, int bandIdx, Band& out) const {
    if(bandIdx < 0 || bandIdx > 2) return;
    std::memcpy(out.data(), g.data() + BAND_OFFSETS[bandIdx], 27);
}


//Vergleicht 2 Grids
//-1 wenn a<b
//0 wenn a=b
//1 wenn a>b
int Sudoku_Solver::compareGrids(const Grid& a, const Grid& b) const {
    uint8_t map[9];

    // Initialisierung basierend auf der ersten Zeile von 'a'
    for (int i = 0; i < 9; ++i) {
        // a[i] enthält Werte 1-9. Wir müssen 1 abziehen für Index 0-8.
        map[a[i] - 1] = i + 1;
    }
   
    for (int i = 9; i < 81; ++i) {
        // Zugriff auf Map: Auch hier 1 vom Wert abziehen
        uint8_t val_relabeled = map[a[i] - 1];
        
        if (val_relabeled < b[i]) return -1;
        if (val_relabeled > b[i]) return 1;
    }
    return 0;
}

//Spiegelt ein Grid an der diagonalen
 void Sudoku_Solver::transposeGrid(const Grid& g, Grid& out) {
    for (int r = 0; r < 9; ++r) {
        const uint8_t* src = g.data() + r * 9;
        out[r]      = src[0]; out[r + 9]  = src[1]; out[r + 18] = src[2];
        out[r + 27] = src[3]; out[r + 36] = src[4]; out[r + 45] = src[5];
        out[r + 54] = src[6]; out[r + 63] = src[7]; out[r + 72] = src[8];
    }
}
//Relabeled ein Band auf die Standard Form
Band Sudoku_Solver::relabelBand(const Band& input) const {
    std::array<uint8_t, 9> map; // Größe 9, uninitialisiert für Speed
    Band output;

    // Erste Zeile (0-8) definiert das Mapping
    for(int i = 0; i < 9; ++i) {
        map[input[i] - 1] = i + 1; // Index: Wert - 1
        output[i] = i + 1;         // Die erste Zeile ist im Output immer 1..9
    }

    // Rest des Bandes (Zeilen 1 und 2) relabeln
    for(int i = 9; i < 27; ++i) {
        output[i] = map[input[i] - 1]; // Index: Wert - 1
    }
    
    return output;
}

//Get Band ID für minimal Check und zum prunen
 int Sudoku_Solver::getBandID(const Band& b) const {
   Band rb=relabelBand(b);
    // Lookup
    auto it = raw_to_id_map.find(rb);
    if (it != raw_to_id_map.end()) return it->second;
    throw std::invalid_argument( "Band could not be found in raw map" );
    return 9999; // Fallback, sollte nicht passieren bei vollständigen Bändern
}

//Vergleicht 2 Bands oder Stacks lexikographisch
//-1 wenn a<b
//0 wenn a=b
//1 wenn a>b
int Sudoku_Solver::compareBands(const Band& a,const Band& b) const{
    //Vergleicht 2 Grids Lexikographisch    
    for (int i = 0; i < 27; ++i) {
        if (a[i] < b[i]) return -1;
        if (a[i] > b[i]) return 1;
    }
    return 0;
}

/*
 * METHODE: compareRelabeledTopBand
 * ------------------------------------------------------------------
 * Vergleicht ein transformiertes Top-Band mit dem Original (Base).
 * Wichtig: Führt Relabeling durch.
 * Return:
 * 1: Candidate ist größer -> Pruning möglich
 * -1: Candidate ist kleiner  -> Gitter ist nicht MinLex
 * 0: Identisch -> Tiefere Prüfung nötig
 */
int Sudoku_Solver::compareRelabeledTopBand(const Band& candidateTop, const Band& baseTop) const {
    uint8_t map[10] = {0}; // Maps raw values to 1..9
    uint8_t next_symbol = 1;

    for (int i = 0; i < 27; ++i) {
        uint8_t val = candidateTop[i];
        
        if (map[val] == 0) {
            map[val] = next_symbol++;
        }
        
        uint8_t mapped_val = map[val];
        
        // Compare mit dem Base Band bzw. Band 1
        if (mapped_val < baseTop[i]) return -1; 
        if (mapped_val > baseTop[i]) return 1;  
    }
    
    return 0; // Tie tiefere Check notwendig
}

   /*
 * METHODE: checkIsMinimal
 * ------------------------------------------------------------------
 * Prüft, ob `baseGrid` der kanonische Vertreter (MinLex) ist.
 * Dazu werden alle relevanten Permutationen (Symmetrien) des Sudokus erzeugt
 * und mit dem Original verglichen.
 *
 * Strategie "Fail-Fast" (Pruning):
 * Statt das ganze permutierte Gitter zu bauen, wird zuerst NUR das neue 
 * Top-Band (Reihen 0-2) betrachtet.
 * - Ist das neue Top-Band kleiner als das Original -> return false (nicht minimal).
 * - Ist es größer -> break (diese Permutation ist harmlos).
 * - Ist es gleich (Tie) -> Erst dann Reihen 3-9 prüfen.
 */
   bool Sudoku_Solver::checkIsMinimal(const Grid& baseGrid, int id_b1, int id_b2, int id_b3, int id_s1, int id_s2, int id_s3) const {
    Grid workGrid;       
    Band topBandBuffer;  
  
    Band baseTopBand;
    std::memcpy(baseTopBand.data(), baseGrid.data(), 27); 

    const int bandIDs[3]  = { id_b1, id_b2, id_b3 };
    const int stackIDs[3] = { id_s1, id_s2, id_s3 };

    for(int phase = 0; phase < 2; ++phase) {
        
        if (phase == 1) {
            // Check um spiegelung an der Diagonalen/ Transposition zu sparen
            //Wenn es einen Stack gibt mit id_s < id_b1 dann kann nicht minimal sein
            if (id_s1 > id_b1 && id_s2 > id_b1 && id_s3 > id_b1) continue;
            transposeGrid(baseGrid, workGrid);
        } else {
            std::memcpy(workGrid.data(), baseGrid.data(), 81);
        }

        const int* currentIDs = (phase == 0) ? bandIDs : stackIDs;

        // LOOP 1: Band Permutations
        for (int bp = 0; bp < 6; bp++) {
            const int* bandP = PERMS_3[bp];

            // Pruning: Wenn die ID des Bands echt größer ist, kann das Grid nicht minimaler werden
            if (currentIDs[bandP[0]] > id_b1) continue;
            
            if (currentIDs[bandP[0]] < id_b1) return false;

            // Pointers to the 3 source bands in workGrid
            const uint8_t* ptrs[3];
            ptrs[0] = workGrid.data() + bandP[0] * 27; // This one moves to Top
            ptrs[1] = workGrid.data() + bandP[1] * 27; // Moves to Middle
            ptrs[2] = workGrid.data() + bandP[2] * 27; // Moves to Bottom

            // Stack Permutations (Swapping columns widely)
            for (int sp = 0; sp < 6; ++sp) {
                const int* stackP = PERMS_3[sp];

                // Column Permutations (Swapping columns locally)
                for (int cp1 = 0; cp1 < 6; cp1++) {
                for (int cp2 = 0; cp2 < 6; cp2++) {
                for (int cp3 = 0; cp3 < 6; cp3++) {
                    const int* colPerms[3] = { PERMS_3[cp1], PERMS_3[cp2], PERMS_3[cp3] };

                    // Reihen Perm für das Top Band
                    for (int rp_top = 0; rp_top < 6; rp_top++) {
                        const int* rowP_top = PERMS_3[rp_top];

                        // Baue nur das Top Band auf
                        for (int r = 0; r < 3; ++r) {
                            int src_r = rowP_top[r];
                            const uint8_t* src_row_ptr = ptrs[0] + src_r * 9; 
                            uint8_t* dst_row_ptr = topBandBuffer.data() + r * 9;

                            for (int s = 0; s < 3; ++s) {
                                int src_s = stackP[s]; 
                                const int* cp = colPerms[src_s];
                                const uint8_t* src_stack_ptr = src_row_ptr + src_s * 3;

                                dst_row_ptr[s*3 + 0] = src_stack_ptr[cp[0]];
                                dst_row_ptr[s*3 + 1] = src_stack_ptr[cp[1]];
                                dst_row_ptr[s*3 + 2] = src_stack_ptr[cp[2]];
                            }
                        }

                        //  CHECK TOP BAND (Optimierung um nicht gleich ein ganzes Grid aufzubauen)
                        int cmp = compareRelabeledTopBand(topBandBuffer, baseTopBand);

                        if (cmp == 1) continue;      // Prune: Wenn das grid echt größer ist
                        if (cmp == -1) return false; // Wenn kleiner baseGrid kann nicht minimal sind
                        
                        //Wenn cmp==0 Ganzes Grid checken bzw wenn erstes Band identisch
                        // Relabeln
                        uint8_t map[10] = {0};
                        uint8_t next = 1;
                        for(uint8_t val : topBandBuffer) {
                            if(map[val] == 0) map[val] = next++;
                        }

                        // LOOP 5 & 6: Row Permutations for Middle and Bottom Bands
                        for (int rp_mid = 0; rp_mid < 6; rp_mid++) {
                        for (int rp_bot = 0; rp_bot < 6; rp_bot++) {
                            
                            // Identity Check man muss kein nicht permutiertes Grid prüfen
                            if (phase == 0 && bp == 0 && sp == 0 && 
                                cp1 == 0 && cp2 == 0 && cp3 == 0 &&
                                rp_top == 0 && rp_mid == 0 && rp_bot == 0) continue;

                            const int* rowP_mid = PERMS_3[rp_mid];
                            const int* rowP_bot = PERMS_3[rp_bot];
                            
                            const uint8_t* src_ptrs_mid_bot[2] = { ptrs[1], ptrs[2] };
                            const int* row_perms[2] = { rowP_mid, rowP_bot };

                            bool branch_is_larger = false;

                            // Check Middle (Band 2) then Bottom (Band 3)
                            for(int band_i = 0; band_i < 2; ++band_i) {
                                for(int r = 0; r < 3; ++r) {
                                    // Calculate Source Row
                                    int src_r = row_perms[band_i][r];
                                    const uint8_t* src_row = src_ptrs_mid_bot[band_i] + src_r * 9;
                                    
                                    
                                    // Offset: 27 (Top is done) + band_i*27 + r*9
                                    const uint8_t* base_row = baseGrid.data() + 27 + band_i*27 + r*9;

                                    for(int s=0; s<3; ++s) {
                                        int src_s = stackP[s];
                                        const int* cp = colPerms[src_s];
                                        const uint8_t* src_stack = src_row + src_s * 3;

                                        for(int k=0; k<3; ++k) {
                                            uint8_t raw_val = src_stack[cp[k]];
                                            
                                            // Relabel mit der map vom Top Band
                                            uint8_t mapped = map[raw_val];
                                            if (mapped == 0) { 
                                                mapped = next++;
                                                map[raw_val] = mapped;
                                            }

                                            uint8_t base_val = base_row[s*3 + k];
                                            
                                            if (mapped < base_val) return false; // kleinere wurde gefunden
                                            if (mapped > base_val) {
                                                branch_is_larger = true;
                                                goto next_perm; // Break inner loop
                                            }
                                        }
                                    }
                                }
                            }
                            next_perm:
                            if (branch_is_larger) continue;
                        }}
                    }
                }}}
            }
        }
    }
    return true; //Grid is MinLex verter seiner Klasse
}