#pragma once
#include <vector>
#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include"Sudoku_Definitions.hpp"

class First_Band_Generator {
private:
    // Helper
    inline bool isSafe(const std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, int num) const;
    void generateRows(std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, uint16_t row_mask, std::vector<Band>& results);
    
    Band relabel(const Band& input) const;
    Band getCanonical(const Band& input) const;

public:
    First_Band_Generator();

    // Generiert ALLES im RAM und füllt die Output-Parameter
    // raw_to_id_map: Mapped JEDES der 2.6M Raw-Bänder auf seine Canonical-ID (0-415)
    // canonical_vector: Liste der 416 einzigartigen kanonischen Bänder (Index = ID)
    void generateAndPopulate(
        std::unordered_map<Band, int, BandHash>& raw_to_id_map,
        std::vector<Band>& canonical_vector
    );
};