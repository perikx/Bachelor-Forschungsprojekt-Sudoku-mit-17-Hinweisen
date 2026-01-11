#include "Unavoidables_In_Band.hpp"
#include <algorithm>
#include <numeric>
#include <vector>
#include <array>
#include <cstring> 
#include <iostream>
#include <bit>

static const std::vector<std::vector<int>> PERMS_3 = {
    {0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}
};

Unavoidables_In_Band::Unavoidables_In_Band() {};

void Unavoidables_In_Band::init(std::unordered_map<Band, int, BandHash> &raw_to_id_map,std::array<int, 416> &canonical_clues){
    std::vector<Band> canon_bands;
    // Generate bands
    band_generator.generateAndPopulate(raw_to_id_map, canon_bands);
    
    std::cout << "Starting Analysis of " << canon_bands.size() << " Minlex Bands." << std::endl;

    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < canon_bands.size(); i++){
        
        auto uas = get_Unavoidables(canon_bands[i]);
        
        int minClues = solve_mhs(uas, 0, 0);

        #pragma omp critical
        {
            std::cout << "Band " << i <<" Uas: "<< uas.size() << " minClues: " << minClues << std::endl; 
            canonical_clues[i] = minClues;
        }  
    }
}

//Convert RC format (e.g., 11, 24) to 0-26 index
//weil komisches Indexing der Blueprints
// 11 -> Row 1, Col 1 -> Index 0
// 24 -> Row 2, Col 4 -> Index 9 + 3 = 12
inline int rc_to_index(int rc) {
    int r = (rc / 10) - 1;
    int c = (rc % 10) - 1;
    return r * 9 + c;
}

// Checkt ob pattern mit Blueprint match
bool check_pattern(const Band& b, const UnavPat& pat) {
    for (int i = 0; i < pat.digits; ++i) {
        const SmallSet& group = pat.groups[i];
        
        // Get the value of the first cell in the group
        // Note: Blueprints use 1-based RC coordinates, we convert to 0-based index
        int first_idx = rc_to_index(group.data[0]);
        uint8_t ref_val = b[first_idx];

        // Check that all other cells in this group have the SAME value
        for (int k = 1; k < group.size; ++k) {
            int idx = rc_to_index(group.data[k]);
            if (b[idx] != ref_val) return false;
        }

        for (int prev = 0; prev < i; ++prev) {
            int prev_idx = rc_to_index(pat.groups[prev].data[0]);
            if (b[prev_idx] == ref_val) return false;
        }
    }
    return true;
}

// Create bitmask for a matched pattern
uint32_t create_mask(const UnavPat& pat, const int* index_map) {
    uint32_t mask = 0;
    for (int i = 0; i < pat.digits; ++i) {
        const SmallSet& group = pat.groups[i];
        for (int k = 0; k < group.size; ++k) {
            int transformed_idx = rc_to_index(group.data[k]);
            int original_idx = index_map[transformed_idx];
            mask |= (1 << original_idx);
        }
    }
    return mask;
}

std::vector<uint32_t> Unavoidables_In_Band::get_Unavoidables(const Band &b) const {
    std::vector<uint32_t> found_uas;
    
    Band transformed;
    //Für Bitmasks
    int index_map[27]; 

    // Loop 1: Row Permutations
    for (const auto& p_row : PERMS_3) {
        const int* pr = p_row.data();

        // Loop 2: Stack Permutations
        for (const auto& p_stack : PERMS_3) {
            const int* ps = p_stack.data();

            // Loop 3: Col Perms for Stack 1 
            for (const auto& p_c1 : PERMS_3) {
                // Loop 4: Col Perms for Stack 2 
                for (const auto& p_c2 : PERMS_3) {
                    
                    const int* pc1 = p_c1.data();
                    const int* pc2 = p_c2.data();

                    // --- Build Stacks 1 & 2 of Transformed Band ---
                    //check 1x2 patterns before building Stack 3
                    for (int r_idx = 0; r_idx < 3; ++r_idx) {
                        int src_r = pr[r_idx];
                        int base_dest_r = r_idx * 9;
                        int base_src_r = src_r * 9;

                        // Fill Stack 0 and Stack 1 (s=0, s=1)
                        for (int s = 0; s < 2; ++s) {
                            int src_s = ps[s];
                            const int* perm = (src_s == 0) ? pc1 : ((src_s == 1) ? pc2 : nullptr); 
                        }
                    }

                    // Loop 5: Col Perms for Stack 3 (Source)
                    for (const auto& p_c3 : PERMS_3) { 
                        const int* pc3 = p_c3.data();

                        // Build Full Transformed Band & Map
                        for (int r_idx = 0; r_idx < 3; ++r_idx) {
                            int src_r = pr[r_idx];
                            int base_dest_r = r_idx * 9;
                            int base_src_r = src_r * 9;

                            for (int s = 0; s < 3; ++s) {
                                int src_s = ps[s];
                                const int* perm = (src_s == 0) ? pc1 : (src_s == 1 ? pc2 : pc3);
                                
                                int base_src_s = base_src_r + src_s * 3;
                                
                                for(int k=0; k<3; ++k) {
                                    int dest_idx = base_dest_r + s * 3 + k;
                                    int src_idx = base_src_s + perm[k];
                                    
                                    transformed[dest_idx] = b[src_idx];
                                    index_map[dest_idx] = src_idx; 
                                }
                            }
                        }

                        // --- Check Blueprints ---

                        // 1. Check 1x2 Patterns 
                        for (const auto& pat : unavpat1x2) {
                            if (check_pattern(transformed, pat)) {
                                found_uas.push_back(create_mask(pat, index_map));
                            }
                        }

                        // 2. Check 1x3 Patterns
                        for (const auto& pat : unavpat1x3) {
                            if (check_pattern(transformed, pat)) {
                                found_uas.push_back(create_mask(pat, index_map));
                            }
                        }
                    }
                }
            }
        }
    }
    
    // Sortieren und duplikate entfernen
    std::sort(found_uas.begin(), found_uas.end());
    found_uas.erase(std::unique(found_uas.begin(), found_uas.end()), found_uas.end());
    
    return found_uas;
}

// Hitting Set Algorithm
int Unavoidables_In_Band::solve_mhs(const std::vector<uint32_t>& uas, int current_k, uint32_t hit_mask) const {
    int min_clues = 27; // Max zellen in einem Band
    mhs_backtrack(uas, 0, 0, min_clues);
    return min_clues;
}

void Unavoidables_In_Band::mhs_backtrack(const std::vector<uint32_t>& uas, uint32_t current_clues, int count, int& min_count) const {
    if (count >= min_count) return;

    int first_unhit = -1;
    for (size_t i = 0; i < uas.size(); ++i) {
        if ((uas[i] & current_clues) == 0) {
            first_unhit = i;
            break;
        }
    }

    if (first_unhit == -1) {
        if (count < min_count) {
            min_count = count;
        }
        return;
    }

    uint32_t ua_mask = uas[first_unhit];
    while (ua_mask) {
        uint32_t cell = ua_mask & -ua_mask; 
        ua_mask ^= cell; 
        mhs_backtrack(uas, current_clues | cell, count + 1, min_count);
    }
}