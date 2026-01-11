#pragma once

#define private public
#include "../../ED_Generator/src/First_Band_Generator.hpp"
#undef private
#include "../../ED_Generator/src/Sudoku_Definitions.hpp"
#include "Uavsets.hpp"

#include <vector>
#include <unordered_map>
#include <cstdint>
#include <array>

class Unavoidables_In_Band{

    private:
    First_Band_Generator band_generator;
    // Returns a vector of bitmasks representing the Unavoidable Sets found in the band.
    // Each uint32_t bitmask corresponds to the 27 cells of the band
    std::vector<uint32_t> get_Unavoidables(const Band &b) const;

    // Calculates the size of the Minimum Hitting Set for the given Unavoidable Sets.
    // Returns the minimum number of clues required.
    int solve_mhs (const std::vector<uint32_t>& uas, int current_k, uint32_t hit_mask) const;

    // Recursive helper for solve_mhs
    void mhs_backtrack(const std::vector<uint32_t>& uas, uint32_t current_clues, int count, int& min_count) const;
    Band relabel(const Band &input) const;

    public:
    Unavoidables_In_Band();
    
    void init(std::unordered_map<Band, int, BandHash>& raw_to_id_map,std::array<int, 416>& canonical_clues);
};