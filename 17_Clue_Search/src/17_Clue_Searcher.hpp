#pragma once
#include "Unavoidables_In_Band.hpp"
#include "../../ED_Generator/src/Sudoku_Definitions.hpp"
#include <vector>
#include <bitset>
#include <array>
#include <fstream>
#include <iostream>
#include <string>
#include <omp.h>


class Searcher {
public:
    Searcher();
    void init();
    void search();
private:
    //DS
    std::array<int, 416> canonical_clues;
    std::unordered_map<Band, int, BandHash> raw_to_id_map; // Für Band-> ID look up
    
    Unavoidables_In_Band band_gen;
    
    //Helfer
    void extractBand(const Grid&, int, Band&) const;
    void extractStack(const Grid&, int, Band&) const;
    Band relabelBand(const Band& input) const;
    int getBandID(const Band& b) const;
    bool readPacked(std::ifstream& in, Grid& g);
};