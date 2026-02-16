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
struct alignas(32)Hitting_Vector{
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


    inline void clone_and_or(const Hitting_Vector& source, const Hitting_Vector& mask) {
        this->bit_count = source.bit_count;
        this->chunks_used = source.chunks_used;
        
       int i = 0;
    
    // 2. AVX LOOP (Der Turbo)
    // Verarbeitet 4 Chunks (256 Bit) pro Takt.
    // WICHTIG: Die Bedingung 'i <= chunks_used - 4' verhindert Abstürze.
    // WICHTIG: 'i += 4', da wir 4 Chunks gleichzeitig erledigen!
    for (; i <= chunks_used - 4; i += 4) {
        
        // Daten laden (Unaligned Load ist sicherheitshalber okay, Aligned wäre besser)
        __m256i v_src = _mm256_loadu_si256((const __m256i*)&source.data[i]);
        __m256i v_mask = _mm256_loadu_si256((const __m256i*)&mask.data[i]);
        
        // Bitwise OR
        __m256i v_res = _mm256_or_si256(v_src, v_mask);
        
        // Zurückspeichern
        _mm256_storeu_si256((__m256i*)&this->data[i], v_res);
    }

    // 3. CLEANUP LOOP (Für den Rest)
    // Falls chunks_used z.B. 6 ist, macht AVX die ersten 4, diese Loop die letzten 2.
    for (; i < chunks_used; ++i) {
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
  
    void PrecomputeDeadMasks(const std::vector<UnavoidableSet>& uas, std::vector<std::array<UnavoidableSet, 81>>& dead_masks);

    // generiert Cliquen um Branches im Search Tree früher zu prunen
    void generateCliques(std::vector<UnavoidableSet> &uas,
                         std::vector<UnavoidableSet> &cliques_size_2,
                         std::vector<UnavoidableSet> &cliques_size_3,
                         std::vector<UnavoidableSet> &cliques_size_4,
                         std::vector<UnavoidableSet> &cliques_size_5);

    // Generiert die Unavoidable Sets
    void get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas);

    
    bool solve_mhs_recursive(const SearchContext &ctx,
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
 
   static std::vector<Hitting_Vector>InitHittingVectors(const std::vector<UnavoidableSet> &U)
{
    // 1. Create array of 81 vectors of the specific type
    std::vector<Hitting_Vector> hitvec(81);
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