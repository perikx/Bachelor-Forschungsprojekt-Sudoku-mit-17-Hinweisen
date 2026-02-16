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
#include <immintrin.h>


/* * STRUCT: Hitting_Vector (Templated)
 * ----------------------
 * Stores a single bit for each Unavoidable Set (0 = not hit, 1 = hit).
 * Wenn wir 2000 Sets haben, nutzen wir ca. 32 Chunks à 64 Bit.
 */
template <int MAX_BITS>
struct alignas(32) Hitting_Vector {
    // Calculate exact number of 64-bit chunks needed at compile time.
    // e.g., 128 bits -> 2 chunks. 1536 bits -> 24 chunks.
    static constexpr int MAX_CHUNKS = (MAX_BITS + 63) / 64;
    
    std::array<uint64_t, MAX_CHUNKS> data; 
    int chunks_used = 0; 
    int bit_count = 0;

    void init(int n) {
        if (n > MAX_BITS) {
            std::cerr << "Error: Size " << n << " exceeds capacity of Hitting_Vec" << MAX_BITS << std::endl;
            std::terminate();
        }

        bit_count = n;
        chunks_used = (n + 63) / 64;

        // Reset only used parts to 0
        if (chunks_used > 0) {
            std::memset(data.data(), 0, chunks_used * sizeof(uint64_t));
        }
    }

    inline void clone_and_or(const Hitting_Vector& source, const Hitting_Vector& mask) {
    this->bit_count = source.bit_count;
    this->chunks_used = source.chunks_used;
    
    int i = 0;
    // 1. MAIN LOOP: Process 4 chunks (256 bits) per iteration
    // Only run this if we have at least 4 chunks left to process
    for (; i <= MAX_CHUNKS - 4; i += 4) {
        // Use loadu (unaligned) to be safe unless you are certain of alignas(32)
        __m256i v_src = _mm256_loadu_si256((const __m256i*)&source.data[i]);
        __m256i v_mask = _mm256_loadu_si256((const __m256i*)&mask.data[i]);
        
        // OR the vectors
        __m256i v_res = _mm256_or_si256(v_src, v_mask);
        
        // Store the result
        _mm256_storeu_si256((__m256i*)&this->data[i], v_res);
    }

    // 2. TAIL LOOP: Process remaining chunks (0 to 3 chunks)
    // AVX cannot handle these without reading out of bounds, so we fall back to scalar
    for (; i < MAX_CHUNKS; ++i) {
        this->data[i] = source.data[i] | mask.data[i];
    }
}

   __forceinline void set_bit(int index) {
        if (index < 0 || index >= bit_count) return;
        data[index / 64] |= (1ULL << (index % 64));
    }

    void bitwise_OR(const Hitting_Vector& state, const Hitting_Vector& mask) {
        // Only loop up to the active size
        for (int i = 0; i < chunks_used; ++i) {
            data[i] = state.data[i] | mask.data[i];
        }
    }

    // Checks if ALL sets are hit (detect solution).
    __forceinline bool is_all_ones() const {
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

    // Checks if ANY set is still unhit (Pruning/Backtracking).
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
        for (int i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val != ~0ULL) { // If not all 1s, there is a 0 here
                // Invert to find the first 1 (which was a 0)
                uint64_t inverted = ~val;
                // __builtin_ctzll is GCC/Clang specific. Use std::countr_zero in C++20
                int bit_idx = __builtin_ctzll(inverted); 
                int index = i * 64 + bit_idx;
                if (index < bit_count) return index;
            }
        }
        return -1;
    }

    // Helper: Iterate over ONLY the unhit indices
    template <typename Func>
    void for_each_unhit_index(Func callback) const {
        for (int i = 0; i < chunks_used; ++i) {
            uint64_t val = data[i];
            if (val == ~0ULL) continue; // Skip 64 hit sets in one check!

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

// ---------------------------------------------------------
// Type Aliases as requested
// ---------------------------------------------------------

using Hitting_Vec128  = Hitting_Vector<128>;
using Hitting_Vec384  = Hitting_Vector<384>;
using Hitting_Vec1280 = Hitting_Vector<1280>;
using Hitting_Vec1536 = Hitting_Vector<1536>;
using Hitting_Vec_Max =Hitting_Vector<32768>;


template <typename T_UAS, typename T_C2, typename T_C3, typename T_C4, typename T_C5>
struct SearchContext {
    const std::vector<UnavoidableSet>& uas;
    const std::vector<std::array<UnavoidableSet, 81>>& dead_masks;
    
    // The masks must match the Hitting_Vector types used in the solver
    const std::vector<T_UAS>& uas_masks;
    const std::vector<T_C2>&  c2_masks;
    const std::vector<T_C3>&  c3_masks;
    const std::vector<T_C4>&  c4_masks;
    const std::vector<T_C5>&  c5_masks;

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
  
    void PrecomputeDeadMasks(const std::vector<UnavoidableSet>& uas, std::vector<std::array<UnavoidableSet, 81>>& dead_masks);

    // generiert Cliquen um Branches im Search Tree früher zu prunen
    void generateCliques(std::vector<UnavoidableSet> &uas,
                         std::vector<UnavoidableSet> &cliques_size_2,
                         std::vector<UnavoidableSet> &cliques_size_3,
                         std::vector<UnavoidableSet> &cliques_size_4,
                         std::vector<UnavoidableSet> &cliques_size_5);

    // Generiert die Unavoidable Sets
    void get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas);



    template <typename V_UAS, typename V_C2, typename V_C3, typename V_C4, typename V_C5>
    bool consolidate_and_solve(const SearchContext<V_UAS,V_C2,V_C3,V_C4,V_C5> &old_ctx,
                                     UnavoidableSet current_clues,
                                     UnavoidableSet dead_clues,
                                     int count,
                                     const Grid &original_grid);

    // Neue rekursive Hilfsfunktion für den Solver
    template <typename V_UAS, typename V_C2, typename V_C3, typename V_C4, typename V_C5>
    bool solve_mhs_recursive(const  SearchContext<V_UAS,V_C2,V_C3,V_C4,V_C5> &ctx,
                                       V_UAS &uas_state,
                                       V_C2 &c2_state,
                                       V_C3 &c3_state,
                                       V_C4 &c4_state,
                                       V_C5 &c5_state,
                                       UnavoidableSet current_clues,
                                       UnavoidableSet dead_clues,
                                       int count,
                                       const Grid &original_grid,
                                       bool consolidated);

 /*
 * FUNKTION: InitHittingVectors
 * ----------------------------
 * Prinzip: Vorberechneter "Invertierter Index" (Lookup Table)
 *
 * Das Problem:
 * Die Rohdaten sagen uns: "Unavoidable Set 5 besteht aus den Zellen {A, B, C}".
 * Im Solver wählen wir aber eine Zelle (z.B. A) und wollen sofort wissen: 
 * "Welche Sets habe ich damit zerstört?"
 *
 * Die Lösung (Transponierung):
 * Wir drehen die Datenstruktur um. Wir erstellen für jede der 81 Zellen eine Bitmaske.
 * - Maske[Zelle_A] hat an Position 5 eine '1'.
 *
 * Der Performance-Gewinn:
 * Statt im Solver über tausende Sets zu iterieren ("Ist Zelle A in Set 1? In Set 2? ..."),
 * machen wir nur eine einzige, extrem schnelle Operation:
 * Current_State = Current_State | Maske[Zelle_A];
 *
 * Das macht das Update des Suchzustands von O(N) zu O(1) (konstante Zeit).
 */
  template <typename HittingVecType>
   static std::vector<HittingVecType> InitHittingVectors(const std::vector<UnavoidableSet> &U)
{
    // 1. Create array of 81 vectors of the specific type
    std::vector<HittingVecType> hitvec(81);
    int m = U.size();

    // 2. Initialize them (allocates stack/memory inside the struct)
    for (int c = 0; c < 81; ++c)
    {
        hitvec[c].init(m);
    }

    // 3. Transpose: For every Set i, set the bit in the corresponding Clues
    for (int i = 0; i < m; ++i)
    {
        U[i].ForEachCell([&](int c) {
            // This calls the .set_bit() of the specific template type
            hitvec[c].set_bit(i); 
        });
    }

    return hitvec;
}
                                      
};