#ifndef SUDOKU_SOLVER_HPP
#define SUDOKU_SOLVER_HPP

#include <vector>
#include <array>
#include <set>
#include <cstdint>
#include <fstream>
#include <unordered_map>
#include "Sudoku_Definitions.hpp"

struct SudokuBuffer;

class Sudoku_Solver {
public:
    Sudoku_Solver();
    void init();
    void generateAndSave(); 

private:
    // Datenstrukturen
    std::vector<Band> canonical_vector;
    std::unordered_map<Band, int, BandHash> raw_to_id_map; // Für Band-> ID look up
    int box_indices[81];

    //Backtracking solver
    long long solve(Grid& g, int cellIdx, int band1Idx, uint16_t* rows, uint16_t* cols, uint16_t* boxes, std::ofstream& outfile) const;

    // Minlex-Checks
    bool checkIsMinimal(const Grid& baseGrid) const;
    int compareBands(const Band& a, const Band& b)const;
    // Helfer
    void extractBand(const Grid& g, int bandIdx, Band& out) const;
    void relabelGrid(const Grid& g, Grid& out) const;
    int compareGridsLex(const Grid& a, const Grid& b) const;
    //Benutzt die Map von First_Bands
    int getBandID(Band b) const;
    Band relabelBand(const Band& input) const;
   
};
#endif