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
    bool checkIsMinimal(const Grid& baseGrid, int id_b1, int id_b2, int id_b3, int id_s1, int id_s2, int id_s3) const;
    bool checkIsMinimalPartial(const Grid& baseGrid) const;
    int compareBands(const Band& a, const Band& b)const;
    // Helfer
    void extractBand(const Grid& g, int bandIdx, Band& out) const;
    void extractStack(const Grid& g, int stackIdx, Band& out) const;
    void relabelGrid(const Grid& g, Grid& out) const;
    int compareGridsLex(const Grid& a, const Grid& b) const;
    static void transposeGrid(const Grid& g, Grid& out);
    //Benutzt die Map von First_Bands
    int getBandID(const Band &b) const;
    Band relabelBand(const Band& input) const;
   
};
#endif