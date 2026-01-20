#include "Unavoidables_In_Band.hpp"
#include <algorithm>
#include <numeric>
#include <vector>
#include <array>
#include <cstring> 
#include <iostream>
#include <bit>

#ifndef __cpp_lib_bitops
    #if defined(_MSC_VER)
        #include <intrin.h>
        #define POPCOUNT(x) __popcnt(x)
        inline int CTZ(uint32_t x) { unsigned long r; _BitScanForward(&r, x); return r; }
    #else
        #define POPCOUNT(x) __builtin_popcount(x)
        #define CTZ(x) __builtin_ctz(x)
    #endif
#else
    #define POPCOUNT(x) std::popcount(x)
    #define CTZ(x) std::countr_zero(x)
#endif

Unavoidables_In_Band::Unavoidables_In_Band() {};

void Unavoidables_In_Band::init(std::unordered_map<Band, int, BandHash> &raw_to_id_map, std::array<int, 416> &canonical_clues) {
    std::vector<Band> canon_bands;
    
    // Generate the 416 MinLex bands
    band_generator.generateAndPopulate(raw_to_id_map, canon_bands);
    
    std::cout << "Starting Analysis of " << canon_bands.size() << " Minlex Bands." << std::endl;

    // Parallel processing to speed up the pre-calculation
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < (int)canon_bands.size(); i++) {
        // 1. Get Unavoidable Sets for this band
        auto uas = get_Unavoidables(canon_bands[i]);

        // 2. Solve MHS to find minimum clues required
        int minClues = solve_mhs(uas, 0, 0);
        
        // 3. Store the result
        canonical_clues[i] = minClues;
        
        
        #pragma omp critical 
        {
             //std::cout << "Band " << i << " (" << uas.size() << " sets) -> MinClues: " << minClues << std::endl;
        }
       
    }
}

std::vector<uint32_t> Unavoidables_In_Band::get_Unavoidables(const Band &b) const {
    uint8_t temp_grid[81] = {0};
    std::memcpy(temp_grid, b.data(), 27);

   
    std::vector<UnavoidableSet> found_sets;
    FindUnavoidableSetsUsingOneBand(temp_grid, found_sets, false);

    
    std::vector<uint32_t> band_uas;
    band_uas.reserve(found_sets.size());

    for (const auto& set : found_sets) {
        uint32_t mask = 0;
        
        for (int i = 0; i < 27; ++i) {
            if (set.HasClue(i)) {
                mask |= (1U << i);
            }
        }
        
        if (mask != 0) {
            band_uas.push_back(mask);
        }
    }

    // Clean up
    std::sort(band_uas.begin(), band_uas.end());
    auto last = std::unique(band_uas.begin(), band_uas.end());
    band_uas.erase(last, band_uas.end());

    return band_uas;
}


int Unavoidables_In_Band::solve_mhs(const std::vector<uint32_t>& uas, int current_k, uint32_t hit_mask) const {
    int min_clues = 27; // Upper bound 
    mhs_backtrack(uas, 0, 0, min_clues);
    return min_clues;
}

void Unavoidables_In_Band::mhs_backtrack(const std::vector<uint32_t>& uas, uint32_t current_clues, int count, int& min_count) const {
    if (count >= min_count) return;

    int best_set_idx = -1;
    int min_size = 33; 

    for (size_t i = 0; i < uas.size(); ++i) {
      
        if ((uas[i] & current_clues) == 0) {
            
            int sz = POPCOUNT(uas[i]);

            if (sz < min_size) {
                min_size = sz;
                best_set_idx = (int)i;
              
                if (min_size == 1) break; 
            }
        }
    }

    if (best_set_idx == -1) {
        min_count = count;
        return;
    }


    uint32_t set_mask = uas[best_set_idx];
    
    while (set_mask) {
        
        int bit = CTZ(set_mask);
        uint32_t clue = (1U << bit);
       
        mhs_backtrack(uas, current_clues | clue, count + 1, min_count);
        
        
        set_mask &= ~clue;
        
       
        if (min_count <= count + 1) return;
    }
}
