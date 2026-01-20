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


class Searcher {
public:
    Searcher();
    void init();
    void search();

private:
    //DS
    std::array<int, 416> canonical_clues;
    std::unordered_map<Band, int, BandHash> raw_to_id_map;
    Unavoidables_In_Band band_gen;

    // Helpers
    void extractBand(const Grid& g, int bandIdx, Band& out) const;
    void extractStack(const Grid& g, int stackIdx, Band& out) const;
    std::vector<UnavoidableSet> extractUnavoidablesInRegion(const std::vector<UnavoidableSet>& uas, int combination) const;
    int getBandID(const Band& b) const;
    bool readPacked(std::ifstream& in, Grid& g);
    Band relabelBand(const Band& input) const;
    void transposeGrid(const Grid& g, Grid& out);

    // MHS Solver
    int solve_mhs(const std::vector<UnavoidableSet>& uas, int max_k) const;
    void mhs_backtrack(const std::vector<UnavoidableSet>& uas, UnavoidableSet current_clues, int count, int& min_count) const;

    //filter
    void get_Unavoidables(const Grid& grid, std::vector<UnavoidableSet>& uas);
    int calculate_mis_lower_bound(std::vector<UnavoidableSet>& uas) const;


    int get_best_cell(const Grid& g) const;
    void solve_unique_counter(Grid& g, int& solutions) const;
    int estimate_difficulty(const Grid& g) const;



};