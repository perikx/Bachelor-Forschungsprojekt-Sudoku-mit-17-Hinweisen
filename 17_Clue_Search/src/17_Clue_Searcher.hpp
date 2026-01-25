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

class Searcher
{
public:
    Searcher();
    void init();
    void search();

private:
    // DS
    std::unordered_map<Band, std::vector<UnavoidableSet>, BandHash> band_uas;
    std::array<int, 416> canonical_clues;
    std::unordered_map<Band, int, BandHash> raw_to_id_map;
    Unavoidables_In_Band band_gen;

    // Helpers
    void extractBand(const Grid &g, int bandIdx, Band &out) const;
    void extractStack(const Grid &g, int stackIdx, Band &out) const;
    std::vector<UnavoidableSet> getBand_uas(const Band &b) const;
    int getBandID(const Band &b) const;

    bool readPacked(std::ifstream &in, Grid &g);
    Band relabelBand(const Band &input) const;
    void transposeGrid(const Grid &g, Grid &out);

    // Für den Filter
   void get_band_Uas(const Grid& grid, std::vector<UnavoidableSet> &uas);

    // Blueprints
    void get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas);

    bool solve_mhs(const std::vector<UnavoidableSet> &uas);

    bool mhs_backtrack(const std::vector<UnavoidableSet> &uas, 
                             std::bitset<81> current_clues, 
                             int count);

    // Heuristik
    int get_best_cell(const Grid &g) const;
    void solve_unique_counter(Grid &g, int &solutions) const;
    int estimate_difficulty(const Grid &g) const;
};