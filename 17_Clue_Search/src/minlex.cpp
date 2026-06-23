/*
 * minlex.cpp — Sudoku MinLex Canonicalizer
 * =========================================
 * Reads completed 9x9 Sudoku grids (81-digit strings) from an input file,
 * computes the minimum lexicographic (MinLex) representative under all
 * Sudoku symmetry transformations, and writes the results to an output file.
 *
 * Sudoku symmetries (preserving the puzzle structure):
 *   1. Permute the 3 bands (row-triples)         — 3! = 6
 *   2. Permute rows within each band              — (3!)^3 = 216
 *   3. Permute the 3 stacks (column-triples)      — 3! = 6
 *   4. Permute columns within each stack           — (3!)^3 = 216
 *   5. Relabel digits 1-9                          — handled on-the-fly
 *   6. Transpose (reflect along main diagonal)     — 2
 *
 * Total structural transformations: 2 × 6 × 216 × 6 × 216 = 3,359,232
 * For each, relabeling is forced (first row → 1,2,...,9), so no extra factor.
 *
 * Usage:
 *   minlex <input_file> <output_file>
 *
 * Input format:  one 81-digit string per line (digits 1-9)
 * Output format: one 81-digit MinLex string per line
 *
 * Build (from 17_Clue_Search/src/build):
 *   cmake .. && cmake --build . --target minlex --config Release
 */

#include <iostream>
#include <fstream>
#include <string>
#include <array>
#include <cstring>
#include <chrono>
#include <cstdint>

using Grid = std::array<uint8_t, 81>;

// All 6 permutations of {0,1,2}
static const int PERMS_3[6][3] = {
    {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
};

// Transpose a 9x9 grid (reflect along main diagonal)
static void transposeGrid(const Grid& g, Grid& out) {
    for (int r = 0; r < 9; ++r) {
        for (int c = 0; c < 9; ++c) {
            out[c * 9 + r] = g[r * 9 + c];
        }
    }
}

/*
 * applyTransformation:
 * Given a (possibly transposed) grid, applies band/row/stack/col permutations
 * and on-the-fly relabeling. Compares against current best (minGrid) as it goes.
 *
 * Returns:
 *  -1 if the transformed+relabeled grid is lexicographically smaller than minGrid
 *   0 if equal
 *   1 if larger (pruned early)
 *
 * If smaller, updates minGrid in-place.
 */
static int applyAndCompare(
    const Grid& src,       // source grid (original or transposed)
    const int* bandPerm,   // which bands go to positions 0,1,2
    const int* stackPerm,  // which stacks go to positions 0,1,2
    const int* rowPerms[3],  // row permutation within each band
    const int* colPerms[3],  // col permutation within each stack
    Grid& minGrid)
{
    uint8_t map[10] = {0}; // relabeling map (0 = unassigned)
    uint8_t next_symbol = 1;
    int result = 0; // 0 = equal so far

    for (int band_dst = 0; band_dst < 3; ++band_dst) {
        int band_src = bandPerm[band_dst];
        const int* rp = rowPerms[band_dst]; // note: row perm for destination band position

        for (int row_in_band = 0; row_in_band < 3; ++row_in_band) {
            int src_row = band_src * 3 + rp[row_in_band];

            for (int stack_dst = 0; stack_dst < 3; ++stack_dst) {
                int stack_src = stackPerm[stack_dst];
                const int* cp = colPerms[stack_dst]; // col perm for destination stack position

                for (int col_in_stack = 0; col_in_stack < 3; ++col_in_stack) {
                    int src_col = stack_src * 3 + cp[col_in_stack];
                    int dst_idx = (band_dst * 3 + row_in_band) * 9 + stack_dst * 3 + col_in_stack;

                    uint8_t raw_val = src[src_row * 9 + src_col];

                    // On-the-fly relabeling
                    if (map[raw_val] == 0) {
                        map[raw_val] = next_symbol++;
                    }
                    uint8_t mapped_val = map[raw_val];

                    if (result == 0) {
                        // Still tied — compare
                        if (mapped_val < minGrid[dst_idx]) {
                            result = -1; // new candidate is smaller
                            minGrid[dst_idx] = mapped_val;
                        } else if (mapped_val > minGrid[dst_idx]) {
                            return 1; // larger, prune
                        }
                    } else {
                        // Already known to be smaller, just fill in
                        minGrid[dst_idx] = mapped_val;
                    }
                }
            }
        }
    }
    return result;
}

/*
 * computeMinLex:
 * Iterates over all 3,359,232 structural symmetries and finds the
 * lexicographically smallest relabeled grid.
 *
 * Row permutations are indexed by the DESTINATION band position, so
 * rowPerms[0] controls which rows appear in the top band of the output, etc.
 * Similarly for colPerms.
 */
static Grid computeMinLex(const Grid& input) {
    Grid minGrid;
    // Initialize minGrid to maximum (all 9s)
    std::memset(minGrid.data(), 9, 81);

    Grid transposed;
    transposeGrid(input, transposed);

    for (int phase = 0; phase < 2; ++phase) {
        const Grid& src = (phase == 0) ? input : transposed;

        // Band permutations
        for (int bp = 0; bp < 6; ++bp) {
            const int* bandPerm = PERMS_3[bp];

            // Stack permutations
            for (int sp = 0; sp < 6; ++sp) {
                const int* stackPerm = PERMS_3[sp];

                // Row permutations within each of the 3 destination bands
                for (int rp0 = 0; rp0 < 6; ++rp0) {
                for (int rp1 = 0; rp1 < 6; ++rp1) {
                for (int rp2 = 0; rp2 < 6; ++rp2) {

                    // Column permutations within each of the 3 destination stacks
                    for (int cp0 = 0; cp0 < 6; ++cp0) {
                    for (int cp1 = 0; cp1 < 6; ++cp1) {
                    for (int cp2 = 0; cp2 < 6; ++cp2) {

                        const int* rowPerms[3]  = { PERMS_3[rp0], PERMS_3[rp1], PERMS_3[rp2] };
                        const int* colPerms[3]  = { PERMS_3[cp0], PERMS_3[cp1], PERMS_3[cp2] };

                        applyAndCompare(src, bandPerm, stackPerm, rowPerms, colPerms, minGrid);

                    }}}
                }}}
            }
        }
    }

    return minGrid;
}

// Parse an 81-character string into a Grid
static bool parseGrid(const std::string& line, Grid& g) {
    if (line.size() < 81) return false;
    for (int i = 0; i < 81; ++i) {
        char ch = line[i];
        if (ch < '1' || ch > '9') return false;
        g[i] = static_cast<uint8_t>(ch - '0');
    }
    return true;
}

// Convert a Grid to an 81-character string
static std::string gridToString(const Grid& g) {
    std::string s(81, ' ');
    for (int i = 0; i < 81; ++i) {
        s[i] = static_cast<char>('0' + g[i]);
    }
    return s;
}

int main(int argc, char* argv[]) {
    std::string inputFile, outputFile;

    if (argc >= 3) {
        inputFile  = argv[1];
        outputFile = argv[2];
    } else {
        // Default paths
        inputFile  = "../data/17_Clue_Puzzles_solutions.txt";
        outputFile = "../data/17_Clue_Puzzles_solutions_minlex.txt";
    }

    std::ifstream infile(inputFile);
    if (!infile.is_open()) {
        std::cerr << "Error: Could not open input file: " << inputFile << std::endl;
        return 1;
    }

    std::ofstream outfile(outputFile);
    if (!outfile.is_open()) {
        std::cerr << "Error: Could not open output file: " << outputFile << std::endl;
        return 1;
    }

    std::cout << "=== Sudoku MinLex Canonicalizer ===" << std::endl;
    std::cout << "Input:  " << inputFile  << std::endl;
    std::cout << "Output: " << outputFile << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    std::string line;
    long long processed = 0;
    long long errors = 0;

    while (std::getline(infile, line)) {
        if (line.empty()) continue;

        // Strip trailing \r if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        Grid g;
        if (!parseGrid(line, g)) {
            std::cerr << "[SKIP] Invalid grid at line " << (processed + errors + 1) << std::endl;
            errors++;
            continue;
        }

        Grid minlex = computeMinLex(g);
        outfile << gridToString(minlex) << "\n";

        processed++;

        if (processed % 100 == 0) {
            auto now = std::chrono::high_resolution_clock::now();
            double elapsed = std::chrono::duration<double>(now - start).count();
            double rate = processed / elapsed;
            std::cout << "\rProcessed " << processed << " grids  (" 
                      << static_cast<int>(rate) << " grids/sec)..." << std::flush;
        }
    }

    infile.close();
    outfile.close();

    auto end = std::chrono::high_resolution_clock::now();
    double total_time = std::chrono::duration<double>(end - start).count();

    std::cout << "\n\n--- Summary ---" << std::endl;
    std::cout << "Grids processed: " << processed << std::endl;
    std::cout << "Errors/skipped:  " << errors << std::endl;
    std::cout << "Time elapsed:    " << total_time << " seconds" << std::endl;
    if (processed > 0) {
        std::cout << "Rate:            " << static_cast<int>(processed / total_time) << " grids/sec" << std::endl;
    }
    std::cout << "Output saved to: " << outputFile << std::endl;

    return 0;
}
