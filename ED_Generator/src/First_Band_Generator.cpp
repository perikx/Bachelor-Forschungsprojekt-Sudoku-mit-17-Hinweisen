#include "First_Band_Generator.hpp"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <vector>
#include <array>
#include <omp.h>

// Pre-computed permutations of Rows {0, 1, 2}
static const std::vector<std::vector<int>> PERMS_3 = {
    {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}
};

ConfigGenerator::ConfigGenerator() {}

bool ConfigGenerator::isSafe(const std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, int num) const {
    // Block Check 
    int block_start_col = (col / 3) * 3;
    for (int r = 0; r < row; ++r) {
        for (int c = block_start_col; c < block_start_col + 3; ++c) {
            if (grid[r][c] == num) return false;
        }
    }

     //Column Check 
    for (int r = 0; r < row; ++r) {
        if (grid[r][col] == num) return false;
    }

    // Check row 
    for (int c = 0; c < col; ++c) {
        if (grid[row][c] == num) return false;
    }

    return true;
}

void ConfigGenerator::generateRows(std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, uint16_t row_mask, std::vector<Band>& results) {
    // Base case: Finished filling the band (Row 3, Col 0 effectively)
    if (row == 3) {
        Band b;
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 9; c++)
                b[r * 9 + c] = grid[r][c];
        results.push_back(b);
        return;
    }

    // Move to next row if end of column
    if (col == 9) {
        generateRows(grid, row + 1, 0, 0, results);
        return;
    }

    // Optimization: Row 0 is fixed to 1..9, no need to generate it
    if (row == 0) {
        grid[0][col] = col + 1;
        generateRows(grid, row, col + 1, 0, results);
        return;
    }

    // Try values 1..9
    for (int num = 1; num <= 9; num++) {
        int bit = (1 << num);
        if (!(row_mask & bit)) { // Row uniqueness
            if (isSafe(grid, row, col, num)) {
                grid[row][col] = num;
                generateRows(grid, row, col + 1, row_mask | bit, results);
            }
        }
    }
}

Band ConfigGenerator::relabel(const Band& input) const {
    Band output;
    uint8_t map[10] = {0}; 
    int next_symbol = 1;
     
    for (int i = 0; i < 9; i++) { 
        uint8_t val = input[i];
        if (map[val] == 0) {
            map[val] = next_symbol++;
        }
    }
    for (size_t i = 0; i < input.size(); ++i) { 
        output[i] = map[input[i]];
    }
    return output;
}

Band ConfigGenerator::getCanonical(const Band& b) const {
    Band min_band = relabel(b); // Start with identity relabel
    Band transformed;

    // 6 (Rows) * 6 (Stacks) * 216 (Cols) also 7776 Symmetries:
    
    // Loop Permutation of Rows (0,1,2)
    for (const auto& p_row : PERMS_3) {
        // Loop Permutation of Stacks (0,1,2)
        for (const auto& p_stack : PERMS_3) {
            // Loop Permutations of Columns within Stacks
            for (const auto& p_c1 : PERMS_3) {     // Stack 0 cols
                for (const auto& p_c2 : PERMS_3) { // Stack 1 cols
                    for (const auto& p_c3 : PERMS_3) { // Stack 2 cols
                        
                        // Construct transformed band
                        for (int r_idx = 0; r_idx < 3; ++r_idx) {
                            int src_r = p_row[r_idx];
                            
                            // Stack 0
                            int src_s0 = p_stack[0];
                            const auto& perm0 = (src_s0 == 0) ? p_c1 : (src_s0 == 1 ? p_c2 : p_c3);
                            for (int c = 0; c < 3; ++c) {
                                transformed[r_idx * 9 + c] = b[src_r * 9 + src_s0 * 3 + perm0[c]];
                            }

                            // Stack 1
                            int src_s1 = p_stack[1];
                            const auto& perm1 = (src_s1 == 0) ? p_c1 : (src_s1 == 1 ? p_c2 : p_c3);
                            for (int c = 0; c < 3; ++c) {
                                transformed[r_idx * 9 + 3 + c] = b[src_r * 9 + src_s1 * 3 + perm1[c]];
                            }

                            // Stack 2
                            int src_s2 = p_stack[2];
                            const auto& perm2 = (src_s2 == 0) ? p_c1 : (src_s2 == 1 ? p_c2 : p_c3);
                            for (int c = 0; c < 3; ++c) {
                                transformed[r_idx * 9 + 6 + c] = b[src_r * 9 + src_s2 * 3 + perm2[c]];
                            }
                        }

                        // Relabel to ensure standard form (First row starts 1,2,3...)
                        // and compare
                        Band candidate = relabel(transformed);
                        if (candidate < min_band) {
                            min_band = candidate;
                        }
                    }
                }
            }
        }
    }
    return min_band;
}

uint64_t ConfigGenerator::generateAndSave(const std::string& filename) {
    std::cout << "Generating all First Bands..." << std::endl;
    
    std::vector<Band> raw_bands;
    raw_bands.reserve(2612736); // Expected 2.612.736 possible Bands (http://www.afjarvis.org.uk/maths/felgenhauer_jarvis_spec1.pdf Seite 3 )
    
    std::array<std::array<uint8_t, 9>, 3> grid;
    
    generateRows(grid, 0, 0, 0, raw_bands);
    
    std::cout << "Generated " << raw_bands.size() << " valid bands." << std::endl;

    if(raw_bands.size() != 2612736) {
        std::cout << "Warning:Generated " << raw_bands.size() << " instead of 2612736 Bands " << std::endl;
    }

    std::cout << "Reducing to Canonical Forms..." << std::endl;
    
    
    int processed = 0;
    int total = raw_bands.size();

    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < total; ++i) {
        Band canon = getCanonical(raw_bands[i]);
        
        #pragma omp critical
        {
            canonical_bands.insert(canon);
            processed++;
            if (processed % 100000 == 0) {
                std::cout << "Processed " << processed << "/" << total 
                          << " | Found: " << canonical_bands.size() << "\r" << std::flush;
            }
        }
    }
    std::cout << std::endl << "Reduction Complete." << std::endl;
    std::cout << "Final Count of Essentially Different First Bands: " << canonical_bands.size() << std::endl;

    if (canonical_bands.size() != 416) {
        std::cerr << "WARNING: Expected 416 bands, but found " << canonical_bands.size() << "!" << std::endl;
    }

    std::cout << "Saving to " << filename << "..." << std::endl;
    std::ofstream outFile(filename, std::ios::binary);
    if (!outFile) return 0;

    for (const auto& band : canonical_bands) {
        outFile.write(reinterpret_cast<const char*>(band.data()), band.size());
    }

    return canonical_bands.size();
}