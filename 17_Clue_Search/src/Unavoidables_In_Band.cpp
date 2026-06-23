#include "Unavoidables_In_Band.hpp"
#include <algorithm>
#include <vector>
#include <array>
#include <cstring> 
#include <iostream>
#include <bitset>
#include <omp.h>

Unavoidables_In_Band::Unavoidables_In_Band() {};

void Unavoidables_In_Band::init(std::unordered_map<Band, int, BandHash> &raw_to_id_map,std::array<int, 416> &canonical_clues) 
{
    std::cout << "[Init] Generating 416 MinLex Bands..." << std::endl;
    std::vector<Band> canon_bands;
    band_generator.generateAndPopulate(raw_to_id_map, canon_bands);

    #pragma omp parallel for schedule(dynamic)
    for (int id = 0; id < 416; ++id) {
        const Band& b = canon_bands[id];
        std::vector<UnavoidableSet> uas;
        get_Unavoidables(b, uas);
        canonical_clues[id] = solve_mhs(uas);
    }
}

void Unavoidables_In_Band::get_Unavoidables(const Band &b, std::vector<UnavoidableSet>& uas) const {
    uas.clear();

    uint8_t temp_grid[81] = {0};
    for(int i = 0; i < 27; ++i) {
        temp_grid[i] = b[i];
    }

    FindUnavoidableSetsUsingOneBand(temp_grid, uas, false);

    if (!uas.empty()) {
        std::sort(uas.begin(), uas.end());
        auto last = std::unique(uas.begin(), uas.end());
        uas.erase(last, uas.end());
    }
}

int Unavoidables_In_Band::solve_mhs(const std::vector<UnavoidableSet>& uas) const {
    if (uas.empty()) return 0;

    UnavoidableSet current_clues; 
    UnavoidableSet dead_clues; 
    
    int min_clues = 27;

    mhs_backtrack(uas, current_clues, dead_clues, 0, min_clues);
    return min_clues;
}

void Unavoidables_In_Band::mhs_backtrack(const std::vector<UnavoidableSet>& uas, 
                                         UnavoidableSet current_clues, 
                                         UnavoidableSet dead_clues,   
                                         int count, 
                                         int& min_count) const 
{
    // Pruning
    if (count >= min_count) return;

    
    // Find the Best Unhit Set 
    int best_set_idx = -1;
    int min_eff_size = 999; 

    for (size_t i = 0; i < uas.size(); ++i) {
        // Only check sets NOT yet hit (Disjoint from current clues)
        if (uas[i].isDisjointFrom(current_clues)) { 
            
            int eff_size = uas[i].EffectiveSize(dead_clues);
            
            if (eff_size < min_eff_size) {
                min_eff_size = eff_size;
                best_set_idx = (int)i;
                
                if (min_eff_size == 0) return; 

                //Cannot get better than 1 stop
                if (min_eff_size == 1) break; 
            }
        }
    }

    if (best_set_idx == -1) {
        min_count = count; // Update global minimum
        return;
    }

    
    // Dead Clue Optimization
    const UnavoidableSet& target_ua = uas[best_set_idx];
    
    UnavoidableSet loop_dead_clues = dead_clues;

    target_ua.ForEachCell([&](int cell_index) {
        
        if (!loop_dead_clues.HasClue(cell_index)) {
            
            if (count + 1 < min_count) {
                
                UnavoidableSet next_clues = current_clues;
                next_clues.AddClue(cell_index);
                
                mhs_backtrack(uas, next_clues, loop_dead_clues, count + 1, min_count);
            }

            // Mark it dead 
            loop_dead_clues.AddClue(cell_index);
        }
    });
}