#include "Unavoidables_In_Band.hpp"
#include <algorithm>
#include <vector>
#include <array>
#include <cstring> 
#include <iostream>
#include <bitset>
#include <omp.h>

// Declare the McGuire function
extern void FindUnavoidableSetsUsingOneBand(uint8_t const* A, std::vector<UnavoidableSet>& sets, bool transpose);

Unavoidables_In_Band::Unavoidables_In_Band() {};

void Unavoidables_In_Band::init(std::unordered_map<Band, int, BandHash> &raw_to_id_map, 
                                std::array<int, 416> &canonical_clues, 
                                std::unordered_map<Band, std::vector<UnavoidableSet>, BandHash>& band_uas) 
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

    std::cout << "[Init] Generating 2.6M Raw Bands..." << std::endl;
    
    // A. Generate the Keys (Bands)
    std::vector<Band> raw_bands;
    raw_bands.reserve(2612736); 
    
    std::array<std::array<uint8_t, 9>, 3> grid;
    for(auto& row : grid) row.fill(0);
    band_generator.generateRows(grid, 0, 0, 0, raw_bands);

    std::cout << "[Init] Calculating UAs for " << raw_bands.size() << " bands..." << std::endl;

    std::vector<std::vector<UnavoidableSet>> uas_storage(raw_bands.size());

    #pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < raw_bands.size(); ++i) {
        get_Unavoidables(raw_bands[i], uas_storage[i]);
        //std::cout<<i<<";"<<uas_storage[i].size()<<std::endl;
    }

    std::cout << "[Init] Populating Map..." << std::endl;
    band_uas.reserve(raw_bands.size());
    for (size_t i = 0; i < raw_bands.size(); ++i) {
        band_uas[raw_bands[i]] = std::move(uas_storage[i]);
    }

    std::cout << "[Init] Complete. Map Size: " << band_uas.size() << std::endl;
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

    for (auto &ua : uas) {
            if (ua.cells.empty()) {
                ua.SyncCells();
            }
        }
}

int Unavoidables_In_Band::solve_mhs(const std::vector<UnavoidableSet>& uas) const {
    if (uas.empty()) return 0;

    int min_clues = 27; 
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
        if ((uas[i].mask & current_clues).none()) { 
            size_t sz = uas[i].mask.count();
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

    const std::bitset<81>& target_ua = uas[best_set_idx].mask;
    
    for (int bit = 0; bit < 27; ++bit) {
        if (target_ua.test(bit)) {
            current_clues.set(bit);
            mhs_backtrack(uas, current_clues, count + 1, min_count);
            current_clues.reset(bit);
            if (min_count <= count + 1) return;
        }
    }
}