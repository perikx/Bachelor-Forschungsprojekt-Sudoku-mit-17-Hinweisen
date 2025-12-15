#pragma once

#include <vector>
#include <string>
#include <set>
#include <array>
#include <map>
#include <cstdint>


using Band = std::array<uint8_t, 27>;
using Grid = std::array<uint8_t, 81>;

class Sudoku_Solver {

private:
    std::set<Band> cannonical_First_Bands;

    std::vector<Band> canonical_vector; 
    std::map<Band, int> canonical_map;

    //Canonicalization

    int getBandID(Band b) const; 

    Band relabel(const Band& input) const;
    Band getCanonical(const Band& input) const;

    //Recursive Solver 
    long long solveRec(Grid& grid, int row, int idxB1,std::ofstream& out) const;
    long long solveRow(Grid& grid, int row, int col, int idxB1,std::ofstream& out) const;
    bool isSafe(const Grid& grid, int row, int col, int num) const;

public:
    Sudoku_Solver();
    void init();
    void generateAndSave(const std::string& filename);
};