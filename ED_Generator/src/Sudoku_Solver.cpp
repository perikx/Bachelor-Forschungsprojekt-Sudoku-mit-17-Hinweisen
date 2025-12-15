#include "Sudoku_Solver.hpp"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <cstdint>
#include <vector>
#include <array>
#include <map>
#include <omp.h>
#include <cstring>
#include <iomanip>
#include <sstream>

#ifndef CONFIG_INPUT_PATH
#define CONFIG_INPUT_PATH "First_Bands.bin"
#endif

namespace {
    // Pre-computed permutations for S3 (0, 1, 2)
    const std::vector<std::vector<int>> perms3 = {
        {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
    };
}

Sudoku_Solver::Sudoku_Solver() {}


/*
 * Lädt die 416 kanonischen Bänder aus der Binärdatei in den Arbeitsspeicher.
 * Erstellt dabei Lookup-Tabellen (Vector & Map) für schnellen Zugriff
 * während der Generierungsphase.
 */
void Sudoku_Solver::init() {
    std::ifstream file(CONFIG_INPUT_PATH, std::ios::binary);    

    if (!file) {
        std::cerr << "Error: Could not open file " << CONFIG_INPUT_PATH << std::endl;
        std::cerr << "Make sure First_Bands.bin is in the same folder as the executable." << std::endl;
        exit(EXIT_FAILURE);
    }

    Band buffer;
    while (file.read(reinterpret_cast<char*>(buffer.data()), buffer.size())) {
        cannonical_First_Bands.insert(buffer);
    }

    std::cout << "Read complete. Stored " << cannonical_First_Bands.size() << " First Bands." << std::endl;

    if(cannonical_First_Bands.size() != 416) {
        std::cerr << "Error: Didn't Read the right number of First Bands (Expected 416)" << std::endl;
    }

    // lookup tables for O(1) access
    int idx = 0;
    canonical_vector.reserve(416);
    for (const auto& band : cannonical_First_Bands) {
        canonical_vector.push_back(band);
        canonical_map[band] = idx++;
    }
}

/*
 * Hauptsteuerungsmethode für Phase 2.
 * Parallelisiert die Abarbeitung der 416 Start-Bänder mittels OpenMP.
 */

void Sudoku_Solver::generateAndSave(const std::string& base_filename) {
    long long global_total = 0;

    // Parallelize over the 416 canonical first bands.
    #pragma omp parallel for schedule(dynamic) reduction(+:global_total)
    for (int i = 0; i < static_cast<int>(canonical_vector.size()); ++i) {
        Band B1 = canonical_vector[i];
        
        // filename: "solutions_band_ID.bin"
        std::stringstream ss;
        ss << "solutions_band_" << i << ".bin"; 
        std::string filename = ss.str();

        std::ofstream outfile(filename, std::ios::binary);
        if (!outfile) {
            #pragma omp critical
            std::cerr << "Error: Could not create " << filename << std::endl;
            continue;
        }

        // Wegen HDD auf nekton
        std::vector<char> buffer(1024 * 1024);
        outfile.rdbuf()->pubsetbuf(buffer.data(), buffer.size());

        // Create local grid and fill Band 1
        Grid grid = {0};
        for(int k=0; k<27; ++k) grid[k] = B1[k];

        // Solve recursively at Row 3 
        long long local_count = solveRec(grid, 3, i, outfile);
        
        global_total += local_count;
        
        // Status update
        #pragma omp critical
        {
            std::cout << "Band " << i << " complete. Found: " << local_count << std::endl;
        }
    }

    std::cout << "Total Essentially Different Grids Saved: " << global_total << std::endl;
}



/*
 * Rekursiver Backtracking-Algorithmus zur Gitter-Vervollständigung.
 * Prüft bei Zeile 6 auf Isomorphien (Pruning) und bei Zeile 9 (volles Gitter)
 * auf Transpositions Symmetrie, um Duplikate auszuschließen.
 * Speichert valide  einzigartige Gitter binär ab (ohne die erste Zeile).
 */
long long Sudoku_Solver::solveRec(Grid& grid, int row, int idxB1, std::ofstream& out) const {
    // 1. Base Case: Full Grid Completed (Row 9)
    if (row == 9) {
        // Symmetrie Check -
        
        // Create Transpose Grid
        Grid tGrid;
        for(int r=0; r<9; ++r) {
            for(int c=0; c<9; ++c) {
                tGrid[c*9 + r] = grid[r*9 + c];
            }
        }
        Band transB1;
        std::copy(tGrid.begin(), tGrid.begin() + 27, transB1.begin());
        
        int transIdx = getBandID(transB1);
        
        // Wenn transpose < B1 dann ist Band 1 nicht min verwerfen 
        if (transIdx < idxB1) return 0;
        
        // Strict Tie-Breaker
        // If Transpose starts with the SAME band ID, full lexicographical compare.
        if (transIdx == idxB1) {
            if (tGrid < grid) return 0; 
        }
        // Write to binary: Skip first 9 bytes (Row 1), save remaining 72 bytes.
        out.write(reinterpret_cast<const char*>(grid.data() + 9), 72);
        
        return 1;
    }

    //Pruning Checkpoint: Band 2 Completed (Row 6)
    if (row == 6) { 
        Band B2;
        std::copy(grid.begin() + 27, grid.begin() + 54, B2.begin());
        
        // Wenn Band2 < Band 1 dann ist es ein duplikat bzw. wir haben es schon betrachtet
        if (getBandID(B2) < idxB1) return 0;
    }

    //Continue generation
    return solveRow(grid, row, 0, idxB1, out);
}

/*
 * Hilfsmethode für das Backtracking innerhalb einer Zeile.
 * Füllt rekursiv Zelle für Zelle von links nach rechts.
 */
long long Sudoku_Solver::solveRow(Grid& grid, int row, int col, int idxB1, std::ofstream& out) const {
    if (col == 9) {
        return solveRec(grid, row + 1, idxB1, out);
    }

    if (grid[row * 9 + col] != 0) {
        return solveRow(grid, row, col + 1, idxB1, out);
    }

    long long count = 0;
    
    // Iterate digits 1-9
    for (uint8_t num = 1; num <= 9; ++num) {
        if (isSafe(grid, row, col, num)) {
            grid[row * 9 + col] = num;
            count += solveRow(grid, row, col + 1, idxB1, out);
            grid[row * 9 + col] = 0; // Backtrack
        }
    }
    return count;
}

/*
 * Sudoku-Gültigkeitsprüfung.
 * Überprüft Zeile, Spalte und 3x3-Block auf Konflikte.
 */
bool Sudoku_Solver::isSafe(const Grid& grid, int row, int col, int num) const {
    // Check Row
    for (int x = 0; x < 9; x++)
        if (grid[row * 9 + x] == num) return false;

    // Check Col 
    for (int x = 0; x < row; x++) 
        if (grid[x * 9 + col] == num) return false;

    // Check Block
    int startRow = row - row % 3;
    int startCol = col - col % 3;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            int r = startRow + i;
            int c = startCol + j;
            // Only check filled cells 
            if (grid[r * 9 + c] == num) return false;
        }
    }
    return true;
}

/*
 * Normiert ein Band, sodass die erste Zeile "1 2 3 ... 9" entspricht.
 * Notwendig für den Vergleich von bands auf Isomorphie.
 */
Band Sudoku_Solver::relabel(const Band& input) const {
    std::array<uint8_t, 10> map = {0}; 
    std::array<uint8_t, 27> output;
    
    for(int i=0; i<9; ++i) map[input[i]] = i + 1;
    for(int i=0; i<27; ++i) output[i] = map[input[i]];
    
    return output;
}
/*
 * Bestimmt die kanonische (lexikografisch kleinste) Form eines Bandes.
 * Prüft alle 7.776 möglichen Symmetrie-Operationen (Permutationen von
 * Zeilen, Spalten und Stacks), um das repräsentative Band zu finden.
 * 
 * Stack Permutations (3! = 6)
 * Column Permutations within Stack 1, 2, 3 (3!^3 = 216)
 * Row Permutations within the band (3! = 6)
 * 6*&*216=7776
 */
Band Sudoku_Solver::getCanonical(const Band& input) const {
    Band minBand = relabel(input); 
    auto getPermuted = [&](const Band& b, const std::vector<int>& pCols, const std::vector<int>& pRows) {
        Band res;
        for(int r=0; r<3; ++r) {
            for(int c=0; c<9; ++c) {
                res[r*9 + c] = b[pRows[r]*9 + pCols[c]];
            }
        }
        return res;
    };

    // Iterate Row Permutations (6)
    for (const auto& rowP : perms3) {
        // Iterate Stack Permutations (6)
        for (const auto& stackP : perms3) {
            
            // Iterate Column Permutations in Stack 0 (6)
            for (const auto& c0 : perms3) {
                // Iterate Column Permutations in Stack 1 (6)
                for (const auto& c1 : perms3) {
                    // Iterate Column Permutations in Stack 2 (6)
                    for (const auto& c2 : perms3) {
                        
                        //global column permutation map
                        std::vector<int> colMap(9);
                        
                        // Offset für Stack 0 is 0
                        colMap[0] = stackP[0]*3 + c0[0];
                        colMap[1] = stackP[0]*3 + c0[1];
                        colMap[2] = stackP[0]*3 + c0[2];
                        
                        // Offset für Stack 1 is 3
                        colMap[3] = stackP[1]*3 + c1[0];
                        colMap[4] = stackP[1]*3 + c1[1];
                        colMap[5] = stackP[1]*3 + c1[2];
                        
                        // Offset für Stack 2 is 6
                        colMap[6] = stackP[2]*3 + c2[0];
                        colMap[7] = stackP[2]*3 + c2[1];
                        colMap[8] = stackP[2]*3 + c2[2];

                        // Full permutation
                        Band candidate = getPermuted(input, colMap, rowP);
                        
                        // Relabel to restore Row 1 
                        candidate = relabel(candidate);
                        
                        if (candidate < minBand) {
                            minBand = candidate;
                        }
                    }
                }
            }
        }
    }
    return minBand;
}

/*
 * Sucht die ID der kanonischen Form des übergebenen Bandes.
 * Nutzt die vorberechnete Map für schnellen Zugriff.
 */
int Sudoku_Solver::getBandID(Band b) const {
    Band canon = getCanonical(b);
    
    // Suche in der Map
    auto it = canonical_map.find(canon);
    if (it != canonical_map.end()) {
        return it->second;
    }
    
    // Should not happen given a complete set of 416 bands
    return -1; 
}