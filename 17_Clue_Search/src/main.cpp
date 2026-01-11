#include "Unavoidables_In_Band.hpp"
#include "17_Clue_Searcher.hpp"
#include <iostream>
#include <chrono>

int main() {

    std::unordered_map<Band,std::vector<uint32_t>,BandHash> band_to_UA;
    std::unordered_map<Band,int,BandHash> band_to_Clues;

    std::cout << "=== 17-Clue Band Database Generator ===\n";
    auto start_bands = std::chrono::high_resolution_clock::now();
   /*Searcher searcher;
   searcher.init();
   searcher.start();*/
   Unavoidables_In_Band bandgen;
   bandgen.init(band_to_UA,band_to_Clues);
   auto end_bands= std::chrono::high_resolution_clock::now();
   std::chrono::duration<double> diff = end_bands- start_bands;
   std::cout<< "Time Elapsed: "<<diff.count()<<std::endl; 
   
    return 0;
}

 