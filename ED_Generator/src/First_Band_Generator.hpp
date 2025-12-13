#pragma once
#include <vector>
#include <array>
#include <string>
#include <fstream>
#include <cstdint>
#include <set>
#include <atomic>
#include <mutex>

// A Band is 3 rows x 9 columns = 27 cells
using Band = std::array<uint8_t, 27>;

class ConfigGenerator {
private:
    // Store the 416 canonical bands here
    std::set<Band> canonical_bands;
    
    // Internal counters
    std::atomic<uint64_t> total_valid_bands{0};
    
    // Helper to check if placing 'num' at (row, col) is valid within the band
    // Grid is 3x9.
    bool isSafe(const std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, int num) const;

    // Recursive backtracking to generate all valid bands given Row 1 is 1..9
    void generateRows(std::array<std::array<uint8_t, 9>, 3>& grid, int row, int col, uint16_t row_mask, std::vector<Band>& results);

    // Canonicalization Helpers
    // Apply relabeling so that the first found numbers become 1, 2, 3...
    Band relabel(const Band& input) const;
    
    // Apply structural symmetries (Rows, Stacks, Columns) and return the lexicographically smallest version
    Band getCanonical(const Band& input) const;

public:
    ConfigGenerator();

    // Main driver: Generates all bands, reduces to 416, and saves to filename
    uint64_t generateAndSave(const std::string& filename);
};