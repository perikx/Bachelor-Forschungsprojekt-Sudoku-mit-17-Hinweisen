#pragma once
#include "Unavoidables_In_Band.hpp"
#include "../../ED_Generator/src/Sudoku_Definitions.hpp"
#include "Uavsets.hpp"
#include <vector>
#include <array>
#include <fstream>
#include <iostream>
#include <string>
#include <omp.h>
#include <bitset>
#include <cstring>
#include <algorithm>
#include <numeric>
#include <map>
#include <set>
#include <chrono>
#include <atomic>

/* * STRUCT: Hitting_Vector
 * ----------------------
 * Es speichert für jedes Unavoidable Set ein einziges Bit (0 = nicht getroffen, 1 = getroffen).
 * Wenn wir 2000 Sets haben, nutzen wir ca. 32 Chunks à 64 Bit.
 */
struct Hitting_Vector{
   // Max bits needed for cliques (32768) / 64 = 512 chunks.
    // 512 * 8 bytes = 4KB. Safe for stack.
    static constexpr int MAX_CHUNKS = 512; 
    
    std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count=0;

    void init(int n) {
        // Just calculate how much of the array we use
        bit_count=n;
        chunks_used = (n + 63) / 64;
        // Reset only used parts to 0
        if (chunks_used > 0) {
            std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        }
        // Safety check
        if (chunks_used > MAX_CHUNKS) {
            std::cerr << "Error: Too many sets for Hitting_Vector!" << std::endl;
            std::terminate();
        }
    }


    void clone_and_or(const Hitting_Vector& source, const Hitting_Vector& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        
        // Only process the active chunks.
        // This is the single biggest performance gain (~20KB -> ~200 Bytes copy).
        for (int i = 0; i < chunks_used; ++i) {
            this->data[i] = source.data[i] | mask.data[i];
        }
    }

    // Since 'data' is a simple array, the default copy constructor 
    // works instantly (memcpy) without calling malloc.
    // Hitting_Vector next = current; // Now very fast!

    void set_bit(int index) {
        if (index < 0) return;
        data[index / 64] |= (1ULL << (index % 64));
    }

    void bitwise_OR(const Hitting_Vector& state, const Hitting_Vector& mask) {
        // Only loop up to the active size
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = state.data[i] | mask.data[i];
        }
    }

    // Checks if ALL sets are hit (used to detect a solution).
    // Returns true if every valid bit is 1.
    bool is_all_ones() const {
        if (bit_count == 0) return true;

        size_t full_chunks = bit_count / 64;
        
        // Check full chunks
        for (size_t i = 0; i < full_chunks; ++i) {
            if (data[i] != ~0ULL) return false; 
        }

        // Check the last partial chunk
        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return false;
        }

        return true;
    }

    // Checks if ANY set is still unhit (used for Pruning/Backtracking).
    bool has_unhit_sets() const {
        if (bit_count == 0) return false;
        
        size_t full_chunks = bit_count / 64;

        for (size_t i = 0; i < full_chunks; ++i) {
            if (data[i] != ~0ULL) return true; // Found a zero!
        }

        int remaining_bits = bit_count % 64;
        if (remaining_bits != 0) {
            uint64_t mask = (1ULL << remaining_bits) - 1;
            if ((data[full_chunks] & mask) != mask) return true;
        }

        return false;
    }

    int get_first_unhit_index() const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { // If not all 1s, there is a 0 here
                // Invert to find the first 1 (which was a 0)
                uint64_t inverted = ~val;
                // Count Trailing Zeros (CTZ) finds the index of the first 1
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    // Helper: Iterate over ONLY the unhit indices
    // This skips fully hit blocks (64 sets) instantly.
    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (size_t i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; // Skip 64 hit sets in one check!

            // Iterate bits in this chunk
            for (int b = 0; b < 64; ++b) {
                int index = i * 64 + b;
                if (index >= bit_count) break;
                
                // If bit is 0 (Unhit), process it
                if (!((val >> b) & 1ULL)) {
                    if (!callback(index)) return; // Allow early break
                }
            }
        }
    }
};


//Wrapper für die verschiedenen Variablen die der MHS braucht
struct SearchContext {
    const std::vector<UnavoidableSet>& uas;
    const std::vector<std::array<UnavoidableSet, 81>>& dead_masks;
    
    const std::vector<Hitting_Vector>& uas_masks;
    const std::vector<Hitting_Vector>& c2_masks;
    const std::vector<Hitting_Vector>& c3_masks;
    const std::vector<Hitting_Vector>& c4_masks;
    const std::vector<Hitting_Vector>& c5_masks;

    const std::vector<UnavoidableSet>& cliques_2;
    const std::vector<UnavoidableSet>& cliques_3;
    const std::vector<UnavoidableSet>& cliques_4;
    const std::vector<UnavoidableSet>& cliques_5;
};


class Searcher
{
public:
    Searcher();
    void init();
    void search();

private:
    // DS
    std::array<int, 416> canonical_clues;
    std::unordered_map<Band, int, BandHash> raw_to_id_map;
    Unavoidables_In_Band band_gen;

    // Helpers
    void extractBand(const Grid &g, int bandIdx, Band &out) const;
    void extractStack(const Grid &g, int stackIdx, Band &out) const;
    int getBandID(const Band &b) const;

    bool readPacked(std::ifstream &in, Grid &g);
    Band relabelBand(const Band &input) const;
    void transposeGrid(const Grid &g, Grid &out);

    char const* grid_to_char(const Grid& g) const;


    int Minimal_Hitting_Set(std::vector<UnavoidableSet> &uas, const Grid &original_grid);

    std::vector<Hitting_Vector> InitHittingVectors(const std::vector<UnavoidableSet>& U);
    void PrecomputeDeadMasks(const std::vector<UnavoidableSet>& uas, std::vector<std::array<UnavoidableSet, 81>>& dead_masks);

    // generiert Cliquen um Branches im Search Tree früher zu prunen
    void generateCliques(std::vector<UnavoidableSet> &uas,
                         std::vector<UnavoidableSet> &cliques_size_2,
                         std::vector<UnavoidableSet> &cliques_size_3,
                         std::vector<UnavoidableSet> &cliques_size_4,
                         std::vector<UnavoidableSet> &cliques_size_5);

    // Blueprints für Unavoidable Sets
    void get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas);

    // Neue rekursive Hilfsfunktion für den Solver
    bool solve_mhs_recursive (const SearchContext &ctx,
                                  Hitting_Vector &uas_state,
                                  Hitting_Vector &c2_state,
                                  Hitting_Vector &c3_state,
                                  Hitting_Vector &c4_state,
                                  Hitting_Vector &c5_state,
                                  UnavoidableSet current_clues,
                                  UnavoidableSet dead_clues,
                                  int count,
                                  const Grid &original_grid,
                                  bool consolidated);
};