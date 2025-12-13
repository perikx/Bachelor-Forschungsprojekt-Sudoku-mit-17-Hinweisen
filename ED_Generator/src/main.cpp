#include "First_Band_Generator.hpp"
#include <iostream>

#ifndef CONFIG_OUTPUT_PATH
#define CONFIG_OUTPUT_PATH "configs.bin"
#endif

int main() {
    std::cout << "--- Sudoku Configuration Generator ---" << std::endl;
    
    ConfigGenerator generator;
    
    std::cout << "Saving to: " << CONFIG_OUTPUT_PATH << std::endl;
    
    // Start Timer
    auto start = std::chrono::high_resolution_clock::now();
    
    generator.generateAndSave(CONFIG_OUTPUT_PATH);
    
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    std::cout << "Time taken: " << elapsed.count() << "s" << std::endl;

    return 0;
}