#include "Unavoidables_In_Band.hpp"
#include <algorithm>
#include <vector>
#include <array>
#include <cstring> 
#include <iostream>
#include <bitset>


Unavoidables_In_Band::Unavoidables_In_Band() {};

void Unavoidables_In_Band::init(std::unordered_map<Band, int, BandHash> &raw_to_id_map, 
                                std::array<int, 416> &canonical_clues, 
                                std::array<std::vector<UnavoidableSet>, 416>& minirow_uas) 
{
    std::vector<Band> canon_bands;
    
    band_generator.generateAndPopulate(raw_to_id_map, canon_bands);

    std::cout << "Pre-calculating UAs and MinCLues for 416 Bands..." << std::endl;
    
    #pragma omp parallel for schedule(dynamic)
    for (int id = 0; id < 416; ++id) {
        const Band& b = canon_bands[id];
        
        std::vector<UnavoidableSet> current_uas;
        get_Unavoidables(b, current_uas);

        // B. Store them in the lookup table
        minirow_uas[id] = current_uas;

        // C. Calculate Minimum Clues (MCB) for this band
        canonical_clues[id] = solve_mhs(current_uas);

        
        minirow_uas[id].erase(
        std::remove_if(minirow_uas[id].begin(), minirow_uas[id].end(), 
            [](const UnavoidableSet& ua) {
                return ua.size() > 6; 
            }
        ),
        minirow_uas[id].end()
    );
    
   
    }
    std::cout << "Band initialization complete." << std::endl;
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

// -----------------------------------------------------------------------------
// Hitting Set Solver
// -----------------------------------------------------------------------------
int Unavoidables_In_Band::solve_mhs(const std::vector<UnavoidableSet>& uas) const {
    if (uas.empty()) return 0;

    int min_clues = 27; // Max possible for a band
    std::bitset<81> empty_clues; 

    mhs_backtrack(uas, empty_clues, 0, min_clues);
    return min_clues;
}

void Unavoidables_In_Band::mhs_backtrack(const std::vector<UnavoidableSet>& uas, 
                                         std::bitset<81> current_clues, 
                                         int count, 
                                         int& min_count) const 
{
    if (count >= min_count) return;

    int best_set_idx = -1;
    size_t min_size = 99; 

    for (size_t i = 0; i < uas.size(); ++i) {
        if ((uas[i].mask & current_clues).none()) { // Intersection check
            size_t sz = uas[i].mask.count();
            if (sz < min_size) {
                min_size = sz;
                best_set_idx = (int)i;
                if (min_size == 1) break; 
            }
        }
    }

    // Base Case: All UAs hit
    if (best_set_idx == -1) {
        min_count = count;
        return;
    }

    // Recursive Step
    const std::bitset<81>& target_ua = uas[best_set_idx].mask;
    
    // Iterate only 0-26 (Band indices)
    for (int bit = 0; bit < 27; ++bit) {
        if (target_ua.test(bit)) {
            current_clues.set(bit);
            mhs_backtrack(uas, current_clues, count + 1, min_count);
            current_clues.reset(bit);
            
            if (min_count <= count + 1) return;
        }
    }
}