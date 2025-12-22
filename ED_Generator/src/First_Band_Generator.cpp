#include "First_Band_Generator.hpp"
#include <iostream>
#include <algorithm>
#include <cstring>
#include <omp.h>
#include<set>

static const std::vector<std::vector<int>> PERMS_3 = {
    {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}
};

First_Band_Generator::First_Band_Generator() {}

// Checkt ob ich num in diesem Feld eintragen darf
inline bool First_Band_Generator::isSafe(const std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, int num) const {
    // Coloumn Check
    for (int r = 0; r < row; ++r) { 
        if (grid[r][col] == num) return false; 
    }
    
    int block_start_col = (col / 3) * 3;
   
    //Block Check
    for (int r = 0; r < row; ++r) {
        for (int c = block_start_col; c < block_start_col + 3; ++c) {
            if (grid[r][c] == num) return false;
        }
    }
    return true;

    //Row check nicht nötig da es in generateRows schon geprüft wird
}


void First_Band_Generator::generateRows(std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, uint16_t row_mask, std::vector<Band>& results) {
    if (row == 3) {
        Band b;
        std::memcpy(b.data(), grid.data(), 27);
        results.push_back(b);
        return;
    }

    if (col == 9) { 
        generateRows(grid, row + 1, 0, 0, results); return; 
    }

    if (row == 0) {
        grid[0][col] = col + 1;
        generateRows(grid, row, col + 1, 0, results);
        return;
    }
    for (int num = 1; num <= 9; num++) {
        int bit = (1 << num);
        if (!(row_mask & bit)) {
            if (isSafe(grid, row, col, num)) {
                grid[row][col] = num;
                generateRows(grid, row, col + 1, row_mask | bit, results);
            }
        }
    }
}

//Normiert die erste Zeile aus -> 123456789
Band First_Band_Generator::relabel(const Band& input) const {
    Band output;
    uint8_t map[10] = {0}; 
    uint8_t next_symbol = 1;
    for (int i = 0; i < 27; i++) {
        uint8_t val = input[i];
        if (map[val] == 0) map[val] = next_symbol++;
        output[i] = map[val];
    }
    return output;
}

Band First_Band_Generator::getCanonical(const Band& b) const {
    Band min_band = relabel(b);
    Band transformed;
    for (const auto& p_row : PERMS_3) {
        for (const auto& p_stack : PERMS_3) {
            for (const auto& p_c1 : PERMS_3) {     
                for (const auto& p_c2 : PERMS_3) { 
                    for (const auto& p_c3 : PERMS_3) { 
                        const int* pr = p_row.data();
                        const int* ps = p_stack.data();
                        const int* pc1 = p_c1.data();
                        const int* pc2 = p_c2.data();
                        const int* pc3 = p_c3.data();
                        for (int r_idx = 0; r_idx < 3; ++r_idx) {
                            int src_r = pr[r_idx];
                            int base_dest_r = r_idx * 9;
                            int base_src_r = src_r * 9;
                            for (int s = 0; s < 3; ++s) {
                                int src_s = ps[s];
                                const int* perm = (src_s == 0) ? pc1 : (src_s == 1 ? pc2 : pc3);
                                int base_src_s = base_src_r + src_s * 3;
                                transformed[base_dest_r + s*3 + 0] = b[base_src_s + perm[0]];
                                transformed[base_dest_r + s*3 + 1] = b[base_src_s + perm[1]];
                                transformed[base_dest_r + s*3 + 2] = b[base_src_s + perm[2]];
                            }
                        }
                        Band candidate = relabel(transformed);
                        if (candidate < min_band) min_band = candidate;
                    }
                }
            }
        }
    }
    return min_band;
}


void First_Band_Generator::generateAndPopulate(std::unordered_map<Band, int, BandHash>& raw_to_id_map,std::vector<Band>& canonical_vector) {

    std::cout << "1. Generating Raw Bands (~2.6M)..." << std::endl;
    std::vector<Band> raw_bands;
    raw_bands.reserve(2612736); 
    std::array<std::array<uint8_t, 9>, 3> grid;
    for(auto& row : grid) row.fill(0);
    generateRows(grid, 0, 0, 0, raw_bands);
    
    std::cout << "2. Calculating Canonicals (Parallel)..." << std::endl;
    // Berechne für alle 2.6M Bänder die kanonische Form parallel
    std::vector<Band> computed_canons(raw_bands.size());
    
    #pragma omp parallel for schedule(dynamic)
    for(size_t i = 0; i < raw_bands.size(); i++) {
        computed_canons[i] = getCanonical(raw_bands[i]); //Mapt alle cannon Bänder zu ihren Symmetrisch Äquivalenten Bändern
    }
    
    std::cout << "3. Building Lookup Maps..." << std::endl;

    // 1. Alle computed_canons in ein Set werfen -> Automatisches Sortieren + Unique
    // std::set sortiert std::array lexikographisch korrekt
    std::set<Band> sorted_unique_canons(computed_canons.begin(), computed_canons.end());

    // 2. Den Vektor befüllen (Index 0 ist jetzt das mathematisch kleinste Band)
    canonical_vector.assign(sorted_unique_canons.begin(), sorted_unique_canons.end());

    // 3. Temporäre Map für schnellen ID-Lookup beim Befüllen der raw_map
    // Wir nutzen std::map hier, damit wir die strikte Ordnung behalten,
    // aber eigentlich reicht hier unordered_map, da canonical_vector schon sortiert ist.
    // Für die Zuweisung ist der Lookup Speed wichtiger.
    std::unordered_map<Band, int, BandHash> canon_to_id;
    for(size_t i = 0; i < canonical_vector.size(); ++i) {
        canon_to_id[canonical_vector[i]] = static_cast<int>(i);
    }
    
    // 4. Raw Map befüllen
    raw_to_id_map.clear();
    raw_to_id_map.reserve(raw_bands.size());
    
    for(size_t i = 0; i < raw_bands.size(); i++) {
        raw_to_id_map[raw_bands[i]] = canon_to_id[computed_canons[i]];
    }
 
    std::cout << "Done. " << canonical_vector.size() << " unique canonicals found." << std::endl;
    std::cout << "Raw Lookup Map size: " << raw_to_id_map.size() << std::endl;
}