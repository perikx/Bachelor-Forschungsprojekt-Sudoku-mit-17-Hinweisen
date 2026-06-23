#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>
#include <chrono>
#include "bb_sudoku_solver.h"
#include "bb_sudoku_tables.h"

int main() {
    std::string filename="17_Clue_Puzzles_Output.txt";
    std::string outFilename="17_Clue_Solutions_Output.txt";
    
    std::ifstream infile(filename);
    if (!infile.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return 1;
    }

    std::ofstream outfile(outFilename);
    if (!outfile.is_open()) {
        std::cerr << "Error: Could not open output file " << outFilename << std::endl;
        return 1;
    }

    std::string line;
    long long total_processed = 0;
    long long valid_unique = 0;
    long long multiple_solutions = 0;
    long long no_solution = 0;
    long long errors = 0;
   
    auto start = std::chrono::high_resolution_clock::now();

    std::cout << "Validating puzzles and saving solutions..." << std::endl;

    while (std::getline(infile, line)) {
       
        if (line.empty()) continue;

       
        if (line.length() >= 81) {
            std::string puzzleStr = line.substr(0, 81);
            
            // Use BritSolver directly to get the solution grid
            BritSolver solver;
            unsigned completions[2][81];
            int solutions = solver.GetNumberOfCompletions(puzzleStr.c_str(), completions);
            
            total_processed++;

            if (solutions == 1) {
                valid_unique++;

                // Convert the solution grid to a string
                std::string solutionStr;
                solutionStr.reserve(81);
                for (int i = 0; i < 81; i++) {
                    solutionStr += static_cast<char>('0' + B2V[completions[0][i]]);
                }

                // Write puzzle and solution to output file
                outfile << puzzleStr << "," << solutionStr << "\n";
            } 
            else if (solutions > 1) {
                multiple_solutions++;
                std::cout << "[FAIL] Multiple solutions (" << solutions << ") for: " << puzzleStr << std::endl;
            } 
            else if (solutions == 0) {
                no_solution++;
                std::cout << "[FAIL] No solution found for: " << puzzleStr << std::endl;
            } 
            else if (solutions == -1) {
                errors++;
                std::cout << "[ERROR] Solver returned -1 (Validation Error) for: " << puzzleStr << std::endl;
            }

            // Optional: Progress indicator for large files
            if (total_processed % 1000 == 0) {
                std::cout << "Processed " << total_processed << " puzzles..." << std::endl;
            }
        }
    }

    infile.close();
    outfile.close();

    std::cout << "\n--- Validation Summary ---" << std::endl;
    std::cout << "Total Puzzles Checked: " << total_processed << std::endl;
    std::cout << "Valid (Unique Solution): " << valid_unique << std::endl;
    std::cout << "Invalid (Multiple Solutions): " << multiple_solutions << std::endl;
    std::cout << "Invalid (No Solution): " << no_solution << std::endl;
    std::cout << "Solver Errors (-1): " << errors << std::endl;
    std::cout << "Solutions saved to: " << outFilename << std::endl;

    auto end= std::chrono::high_resolution_clock::now();

    std::chrono::duration<double> diff =end-start;

     std::cout<<"Time Elapsed: "<< diff.count() <<std::endl;


    // Return 0 if all puzzles were valid, 1 otherwise
    if (valid_unique == total_processed && total_processed > 0) {
        std::cout << "SUCCESS: All puzzles are valid 17-clue sudokus." << std::endl;
        return 0;
    } else {
        std::cout << "FAILURE: Some puzzles were invalid." << std::endl;
        return 1;
    }
}