#pragma once
#include "Unavoidables_In_Band.hpp"
#include "../../ED_Generator/src/Sudoku_Definitions.hpp"
#include "Uavsets.hpp"
#include "Hitting_Vectors.hpp"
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


//Wrapper für die verschiedenen Variablen die der MHS braucht
struct SearchContext {
    const std::vector<UnavoidableSet>& uas;
    const std::vector<std::array<UnavoidableSet, 81>>& dead_masks;
    
    const std::vector<Hitting_Vector_1280>& uas_masks;
    
    // --- UPDATED TYPES ---
    const std::vector<Hitting_Vector_10240>& consolidated_c2_masks; 
    const std::vector<Hitting_Vector_8192>& consolidated_c3_masks;  
    const std::vector<Hitting_Vector_5120>& consolidated_c4_masks; 
    const std::vector<Hitting_Vector_2560>& consolidated_c5_masks; 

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

    // Blueprints für Unavoidable Sets
    void get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas);

    bool solve_mhs_recursive(const SearchContext &ctx,
                             Hitting_Vector_1280 &uas_state,
                             Hitting_Vector &c2_state,
                             Hitting_Vector &c3_state,
                             Hitting_Vector &c4_state,
                             Hitting_Vector &c5_state,
                             Hitting_Vector_10240 &consolidated_c2_state,
                             Hitting_Vector_8192 &consolidated_c3_state,
                             Hitting_Vector_5120 &consolidated_c4_state,
                             Hitting_Vector_2560 &consolidated_c5_state,
                             UnavoidableSet current_clues,
                             UnavoidableSet dead_clues,
                             int count,
                             const Grid &original_grid,
                             bool consolidated);

    /*
     * FUNKTION: GenerateHitVec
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

    static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_128> &hitvec)
    {
        hitvec.resize(81);
        int m = U.size();
        for (int c = 0; c < 81; ++c)
        {
            hitvec[c].init(m);
        }
        for (int i = 0; i < m; ++i)
        {
            U[i].ForEachCell([&](int c)
                             { hitvec[c].set_bit(i); });
        }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_384>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_1280>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_1536>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_10240>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_8192>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_5120>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}

static void GenerateHitVec(const std::vector<UnavoidableSet> &U, std::vector<Hitting_Vector_2560>& hitvec) {
    hitvec.resize(81);
    int m = U.size();
    for (int c = 0; c < 81; ++c) { hitvec[c].init(m); }
    for (int i = 0; i < m; ++i) {
        U[i].ForEachCell([&](int c) { hitvec[c].set_bit(i); });
    }
}
                                      
};