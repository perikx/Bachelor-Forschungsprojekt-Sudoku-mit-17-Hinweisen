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
#include <bitset>

class Unavoidables_In_Band {

private:
    First_Band_Generator band_generator;

    void get_Unavoidables(const Band &b, std::vector<UnavoidableSet>& uas) const;

    
    int solve_mhs(const std::vector<UnavoidableSet>& uas) const;

   
    void mhs_backtrack(const std::vector<UnavoidableSet>& uas, 
                       std::bitset<81> current_clues, 
                       int count, 
                       int& min_count) const;

public:
    Unavoidables_In_Band();
    
    // Populates raw_to_id_map, canonical_clues (MCB), and minirow_uas (Lookup Table)
    void init(std::unordered_map<Band, int, BandHash>& raw_to_id_map, 
              std::array<int, 416>& canonical_clues, 
            std::unordered_map<Band, std::vector<UnavoidableSet>, BandHash>& band_uas);
};