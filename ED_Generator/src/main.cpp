#include "First_Band_Generator.hpp"
#include "Sudoku_Solver.hpp"
#include <iostream>
#include <chrono>

#ifndef CONFIG_OUTPUT_PATH
#define CONFIG_OUTPUT_PATH "First_Bands.bin"
#endif

int main() {
    std::cout << "--- Sudoku Configuration Generator ---" << std::endl;
    
    First_Band First_Bands;
    
    std::cout << "Phase 1: Generating First Bands..." << std::endl;
    std::cout << "Saving to: " << CONFIG_OUTPUT_PATH << std::endl;
    
    // Start Timer
    auto start = std::chrono::high_resolution_clock::now();
    
    First_Bands.generateAndSave(CONFIG_OUTPUT_PATH);
    
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Phase 1 Time taken: " << elapsed.count() << "s" << std::endl;

    std::cout << "--- Starting Phase 2: Generating ED Grids ---" << std::endl;

    Sudoku_Solver solver;

    // Load the bands
    solver.init();

    // files saved to local folder
    solver.generateAndSave("ED_Sudoku"); 

    return 0;
}