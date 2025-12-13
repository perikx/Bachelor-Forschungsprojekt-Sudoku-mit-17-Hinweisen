#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cstdint>

#ifndef CONFIG_INPUT_PATH
#define CONFIG_INPUT_PATH "configs.bin"
#endif

#ifndef CONFIG_OUTPUT_PATH
#define CONFIG_OUTPUT_PATH "config_string.txt"
#endif

// Configuration
const int ROWS = 3;
const int COLS = 9;
const int BAND_SIZE = 27; 
const size_t BUFFER_SIZE = 1048576; 

// Helper to format the raw bytes into a readable grid string
std::string formatBand(const std::vector<uint8_t>& bandData) {
    std::stringstream ss;
    // Top Border
    ss << "+-------+-------+-------+\n";
    
    for (int r = 0; r < ROWS; ++r) {
        ss << "| ";
        for (int c = 0; c < COLS; ++c) {
            // Convert byte to integer for printing
            ss << (int)bandData[r * COLS + c] << " ";
            
            // Vertical separators after every 3rd number
            if ((c + 1) % 3 == 0) ss << "| ";
        }
        ss << "\n";
    }
    // Bottom Border
    ss << "+-------+-------+-------+";
    return ss.str();
}

int main(int argc, char* argv[]) {
    
    std::string inputPath = CONFIG_INPUT_PATH;
    if (argc > 1) {
        inputPath = argv[1];
    }

    
    std::string outputPath = CONFIG_OUTPUT_PATH;

    // Open Input File 
    std::ifstream inFile(inputPath, std::ios::binary);
    if (!inFile) {
        std::cerr << "Error: Could not open input file '" << inputPath << "'." << std::endl;
        return 1;
    }
    
    char* fileBuffer = new char[BUFFER_SIZE];
    inFile.rdbuf()->pubsetbuf(fileBuffer, BUFFER_SIZE);

    // Open Output File
    std::ofstream outFile(outputPath);
    if (!outFile) {
        std::cerr << "Error: Could not create output file '" << outputPath << "'." << std::endl;
        delete[] fileBuffer;
        return 1;
    }

    std::cout << "Converting '" << inputPath << "' to '" << outputPath << "'..." << std::endl;
   
    std::vector<uint8_t> band(BAND_SIZE);
    uint64_t count = 0;

    while (inFile.read(reinterpret_cast<char*>(band.data()), BAND_SIZE)) {
        // Double check we actually read a full band
        if (inFile.gcount() != BAND_SIZE) break;

        count++;
        
        // Write Header
        outFile << "Band #" << count << ":\n";
        
        // Write Formatted Grid
        outFile << formatBand(band) << "\n\n";
    }

    std::cout << "Success! Wrote " << count << " bands to " << outputPath << "." << std::endl;

    // Cleanup
    delete[] fileBuffer;
    return 0;
}