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

    // Für den Filter
    int get_max_Clique(std::vector<UnavoidableSet> &uas);
    std::vector<UnavoidableSet> get_small_Uas(std::vector<UnavoidableSet> &uas);

    int Minimal_Hitting_Set(std::vector<UnavoidableSet> &uas, const Grid &original_grid);

    // generiert Cliquen um Branches im Search Tree früher zu prunen
    void generateCliques(std::vector<UnavoidableSet> &uas,
                         std::vector<UnavoidableSet> &cliques_size_2,
                         std::vector<UnavoidableSet> &cliques_size_3,
                         std::vector<UnavoidableSet> &cliques_size_4,
                         std::vector<UnavoidableSet> &cliques_size_5);

    // Blueprints für Unavoidable Sets
    void get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas);

    // Neue rekursive Hilfsfunktion für den Solver
    bool solve_mhs_recursive(const std::vector<UnavoidableSet> &uas,
                             UnavoidableSet current_clues,
                              UnavoidableSet dead_clues,
                             int count,
                             const Grid &original_grid,
                             std::vector<UnavoidableSet> &cliques_size_2,
                             std::vector<UnavoidableSet> &cliques_size_3,
                             std::vector<UnavoidableSet> &cliques_size_4,
                             std::vector<UnavoidableSet> &cliques_size_5);
};
