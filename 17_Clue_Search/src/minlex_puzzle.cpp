/*
 * minlex_puzzle.cpp — MinLex Canonicalizer for 17-clue PUZZLES
 * ==============================================================
 * Same algorithm as minlex.cpp but handles puzzles (with 0 = empty cell)
 * instead of complete grids.
 *
 * For puzzles, 0 (empty) stays as 0 during relabeling.
 * The first non-zero digit seen becomes 1, second becomes 2, etc.
 *
 * Output format uses '.' for empty cells to match the known puzzle list format.
 *
 * Usage:
 *   minlex_puzzle <input_file> <output_file>
 *
 * Input:  81-char strings using '0' for empty cells (one per line)
 * Output: 81-char MinLex strings using '.' for empty cells (one per line)
 */

#include <iostream>
#include <fstream>
#include <string>
#include <array>
#include <cstring>
#include <chrono>
#include <cstdint>

using Puzzle = std::array<uint8_t, 81>;

static const int PERMS_3[6][3] = {
    {0,1,2}, {0,2,1}, {1,0,2}, {1,2,0}, {2,0,1}, {2,1,0}
};

static void transposePuzzle(const Puzzle& g, Puzzle& out) {
    for (int r = 0; r < 9; ++r)
        for (int c = 0; c < 9; ++c)
            out[c * 9 + r] = g[r * 9 + c];
}

/*
 * Apply structural transformation and relabel on-the-fly.
 * Compare against current minPuzzle as we go (early termination).
 *
 * Returns:
 *  -1 if new candidate is smaller -> updates minPuzzle
 *   0 if equal
 *   1 if larger (pruned early)
 */
static int applyAndCompare(
    const Puzzle& src,
    const int* bandPerm,
    const int* stackPerm,
    const int* rowPerms[3],
    const int* colPerms[3],
    Puzzle& minPuzzle)
{
    uint8_t map[10] = {0};  // relabeling map; map[0] stays 0
    uint8_t next_symbol = 1;
    int result = 0;  // 0 = equal so far

    for (int bd = 0; bd < 3; ++bd) {
        int bs = bandPerm[bd];
        const int* rp = rowPerms[bs];  // row perm for SOURCE band

        for (int rib = 0; rib < 3; ++rib) {
            int src_row = bs * 3 + rp[rib];

            for (int sd = 0; sd < 3; ++sd) {
                int ss = stackPerm[sd];
                const int* cp = colPerms[ss];  // col perm for SOURCE stack

                for (int cis = 0; cis < 3; ++cis) {
                    int src_col = ss * 3 + cp[cis];
                    int dst_idx = (bd * 3 + rib) * 9 + sd * 3 + cis;

                    uint8_t raw_val = src[src_row * 9 + src_col];
                    uint8_t mapped_val;

                    if (raw_val == 0) {
                        mapped_val = 0;  // empty stays empty
                    } else {
                        if (map[raw_val] == 0) {
                            map[raw_val] = next_symbol++;
                        }
                        mapped_val = map[raw_val];
                    }

                    if (result == 0) {
                        if (mapped_val < minPuzzle[dst_idx]) {
                            result = -1;
                            minPuzzle[dst_idx] = mapped_val;
                        } else if (mapped_val > minPuzzle[dst_idx]) {
                            return 1;  // larger, prune
                        }
                    } else {
                        minPuzzle[dst_idx] = mapped_val;
                    }
                }
            }
        }
    }
    return result;
}

static Puzzle computeMinLexPuzzle(const Puzzle& input) {
    Puzzle minPuzzle;
    std::memset(minPuzzle.data(), 9, 81);  // Initialize to maximum

    Puzzle transposed;
    transposePuzzle(input, transposed);

    for (int phase = 0; phase < 2; ++phase) {
        const Puzzle& src = (phase == 0) ? input : transposed;

        for (int bp = 0; bp < 6; ++bp) {
            const int* bandPerm = PERMS_3[bp];

            for (int sp = 0; sp < 6; ++sp) {
                const int* stackPerm = PERMS_3[sp];

                for (int rp0 = 0; rp0 < 6; ++rp0) {
                for (int rp1 = 0; rp1 < 6; ++rp1) {
                for (int rp2 = 0; rp2 < 6; ++rp2) {

                    for (int cp0 = 0; cp0 < 6; ++cp0) {
                    for (int cp1 = 0; cp1 < 6; ++cp1) {
                    for (int cp2 = 0; cp2 < 6; ++cp2) {

                        const int* rowPerms[3]  = { PERMS_3[rp0], PERMS_3[rp1], PERMS_3[rp2] };
                        const int* colPerms[3]  = { PERMS_3[cp0], PERMS_3[cp1], PERMS_3[cp2] };

                        applyAndCompare(src, bandPerm, stackPerm, rowPerms, colPerms, minPuzzle);

                    }}}
                }}}
            }
        }
    }

    return minPuzzle;
}

static bool parsePuzzle(const std::string& line, Puzzle& p) {
    if (line.size() < 81) return false;
    for (int i = 0; i < 81; ++i) {
        char ch = line[i];
        if (ch == '.' || ch == '0') {
            p[i] = 0;
        } else if (ch >= '1' && ch <= '9') {
            p[i] = static_cast<uint8_t>(ch - '0');
        } else {
            return false;
        }
    }
    return true;
}

static std::string puzzleToString(const Puzzle& p) {
    std::string s(81, ' ');
    for (int i = 0; i < 81; ++i) {
        s[i] = (p[i] == 0) ? '.' : static_cast<char>('0' + p[i]);
    }
    return s;
}

int main(int argc, char* argv[]) {
    std::string inputFile, outputFile;

    if (argc >= 3) {
        inputFile  = argv[1];
        outputFile = argv[2];
    } else {
        std::cerr << "Usage: minlex_puzzle <input_file> <output_file>" << std::endl;
        return 1;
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

    std::cout << "=== Puzzle MinLex Canonicalizer ===" << std::endl;
    std::cout << "Input:  " << inputFile  << std::endl;
    std::cout << "Output: " << outputFile << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    std::string line;
    long long processed = 0;
    long long errors = 0;

    while (std::getline(infile, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // Handle solution files: take only puzzle part before comma
        std::string puzzlePart = line;
        auto commaPos = line.find(',');
        if (commaPos != std::string::npos) {
            puzzlePart = line.substr(0, commaPos);
        }

        Puzzle p;
        if (!parsePuzzle(puzzlePart, p)) {
            std::cerr << "[SKIP] Invalid puzzle at line " << (processed + errors + 1) << std::endl;
            errors++;
            continue;
        }

        Puzzle minlex = computeMinLexPuzzle(p);
        outfile << puzzleToString(minlex) << "\n";

        processed++;

        if (processed % 100 == 0) {
            auto now = std::chrono::high_resolution_clock::now();
            double elapsed = std::chrono::duration<double>(now - start).count();
            double rate = processed / elapsed;
            std::cout << "\rProcessed " << processed << " puzzles  ("
                      << static_cast<int>(rate) << " puzzles/sec)..." << std::flush;
        }
    }

    infile.close();
    outfile.close();

    auto end = std::chrono::high_resolution_clock::now();
    double total_time = std::chrono::duration<double>(end - start).count();

    std::cout << "\n\n--- Summary ---" << std::endl;
    std::cout << "Puzzles processed: " << processed << std::endl;
    std::cout << "Errors/skipped:    " << errors << std::endl;
    std::cout << "Time elapsed:      " << total_time << " seconds" << std::endl;
    if (processed > 0) {
        std::cout << "Rate:              " << static_cast<int>(processed / total_time) << " puzzles/sec" << std::endl;
    }
    std::cout << "Output saved to:   " << outputFile << std::endl;

    return 0;
}
