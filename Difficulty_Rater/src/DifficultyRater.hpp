#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

// ── Bitmask helpers ──────────────────────────────────────────────
// Candidates stored as bits 1..9  (bit 0 unused).
// e.g. digit 3 → bit 3 → 0b1000 = 8
inline constexpr uint16_t digit_bit(int d) { return 1u << d; }
inline int popcount16(uint16_t v) { return __builtin_popcount(v); }
inline int lowest_digit(uint16_t v) { return __builtin_ctz(v); } // returns bit index

// ── Technique levels (Sudoku Explainer v1.2.1 scale) ─────────────
enum class Technique : uint8_t {
    None                = 0,
    FullHouse           = 1,   // 1.0
    HiddenSingleBlock   = 2,   // 1.2
    HiddenSingleLine    = 3,   // 1.5
    DirectPointing      = 4,   // 1.7
    DirectClaiming      = 5,   // 1.9
    DirectHiddenPair    = 6,   // 2.0
    NakedSingle         = 7,   // 2.3
    DirectHiddenTriple  = 8,   // 2.5
    Pointing            = 9,   // 2.6
    Claiming            = 10,  // 2.8
    NakedPair           = 11,  // 3.0
    XWing               = 12,  // 3.2
    HiddenPair          = 13,  // 3.4
    NakedTriple         = 14,  // 3.6
    Swordfish           = 15,  // 3.8
    HiddenTriple        = 16,  // 4.0
    Unsolved            = 17,  // > 4.0  (needs chains / guessing)
};

inline double technique_ser(Technique t) {
    switch (t) {
        case Technique::FullHouse:          return 1.0;
        case Technique::HiddenSingleBlock:  return 1.2;
        case Technique::HiddenSingleLine:   return 1.5;
        case Technique::DirectPointing:     return 1.7;
        case Technique::DirectClaiming:     return 1.9;
        case Technique::DirectHiddenPair:   return 2.0;
        case Technique::NakedSingle:        return 2.3;
        case Technique::DirectHiddenTriple: return 2.5;
        case Technique::Pointing:           return 2.6;
        case Technique::Claiming:           return 2.8;
        case Technique::NakedPair:          return 3.0;
        case Technique::XWing:              return 3.2;
        case Technique::HiddenPair:         return 3.4;
        case Technique::NakedTriple:        return 3.6;
        case Technique::Swordfish:          return 3.8;
        case Technique::HiddenTriple:       return 4.0;
        case Technique::Unsolved:           return 5.0;
        default:                            return 0.0;
    }
}

inline const char* technique_name(Technique t) {
    switch (t) {
        case Technique::FullHouse:          return "Full House";
        case Technique::HiddenSingleBlock:  return "Hidden Single (Block)";
        case Technique::HiddenSingleLine:   return "Hidden Single (Line)";
        case Technique::DirectPointing:     return "Direct Pointing";
        case Technique::DirectClaiming:     return "Direct Claiming";
        case Technique::DirectHiddenPair:   return "Direct Hidden Pair";
        case Technique::NakedSingle:        return "Naked Single";
        case Technique::DirectHiddenTriple: return "Direct Hidden Triple";
        case Technique::Pointing:           return "Pointing";
        case Technique::Claiming:           return "Claiming";
        case Technique::NakedPair:          return "Naked Pair";
        case Technique::XWing:              return "X-Wing";
        case Technique::HiddenPair:         return "Hidden Pair";
        case Technique::NakedTriple:        return "Naked Triple";
        case Technique::Swordfish:          return "Swordfish";
        case Technique::HiddenTriple:       return "Hidden Triple";
        case Technique::Unsolved:           return "Unsolved (>HTriple)";
        default:                            return "None";
    }
}

// ── Result of rating one puzzle ──────────────────────────────────
struct RatingResult {
    double    ser_rating;          // highest technique SER value
    Technique hardest_technique;   // enum of the hardest technique used
    int       total_steps;         // total cell placements
    int       bottleneck_count;    // steps where exactly 1 cell was solvable
    double    dependency;          // Pelánek-style: 1 / mean(solvable per step)
    double    mean_solvable;       // average # solvable cells per step
    bool      solved;              // fully solved?
    std::array<int, 20> technique_counts{}; // how often each technique was used
};

// ── Helper for direct technique checks ───────────────────────────
struct DirectPlacement { int cell = -1; int digit = -1; };

// ── The rater class ──────────────────────────────────────────────
class DifficultyRater {
public:
    RatingResult rate(const std::string& puzzle_81);

private:
    // Grid state
    std::array<uint8_t, 81>  grid_{};       // 0 = unsolved, 1-9 = digit
    std::array<uint16_t, 81> candidates_{}; // bitmask of remaining candidates

    // Lookup tables: which cells belong to which units
    static constexpr int row_of(int cell) { return cell / 9; }
    static constexpr int col_of(int cell) { return cell % 9; }
    static constexpr int box_of(int cell) { return (cell / 27) * 3 + (cell % 9) / 3; }

    // Unit cell lists (populated once)
    std::array<std::array<int, 9>, 9> row_cells_{};
    std::array<std::array<int, 9>, 9> col_cells_{};
    std::array<std::array<int, 9>, 9> box_cells_{};

    void init_units();
    void init_grid(const std::string& puzzle_81);
    void place_digit(int cell, int digit);
    void eliminate(int cell, int digit);

    int  count_solvable_cells(); // for bottleneck detection

    // Check if eliminating digit elim_d from given cells would create a
    // hidden single in one of the unit types in `units` (see kUnit*).
    // Like SE v1.2.1, direct techniques only count if they lead to a hidden
    // single; naked singles are rated separately (2.3). Does NOT modify state:
    // as in SE, a direct technique only places the hidden single and keeps no
    // other eliminations (see SE FAQ, "Direct Pointing" vs. "Pointing").
    static constexpr int kUnitRow = 1, kUnitCol = 2, kUnitBox = 4;
    DirectPlacement find_direct_placement(int elim_d, const int* cells, int n, int units);

    // Techniques – return true if they made progress  (SE v1.2.1 order)
    bool apply_full_house();                // 1.0
    bool apply_hidden_singles_block();      // 1.2
    bool apply_hidden_singles_line();       // 1.5
    bool apply_direct_pointing();           // 1.7
    bool apply_direct_claiming();           // 1.9
    bool apply_direct_hidden_pairs();       // 2.0
    bool apply_naked_singles();             // 2.3
    bool apply_direct_hidden_triples();     // 2.5
    bool apply_pointing();                  // 2.6
    bool apply_claiming();                  // 2.8
    bool apply_naked_pairs();               // 3.0
    bool apply_xwing();                     // 3.2
    bool apply_hidden_pairs();              // 3.4
    bool apply_naked_triples();             // 3.6
    bool apply_swordfish();                 // 3.8
    bool apply_hidden_triples();            // 4.0
};
