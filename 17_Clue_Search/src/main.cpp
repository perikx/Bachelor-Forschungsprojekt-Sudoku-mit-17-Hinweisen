#include "Unavoidables_In_Band.hpp"
#include "17_Clue_Searcher.hpp"
#include <iostream>
#include <chrono>

int main() {

    Searcher searcher;
    //searcher.init();

    std::cout << "=== 17-Clue Searcher Generator ===\n";
    auto start_bands = std::chrono::high_resolution_clock::now();

   searcher.search();
   
   auto end_bands= std::chrono::high_resolution_clock::now();
   std::chrono::duration<double> diff = end_bands- start_bands;
   std::cout<< "Time Elapsed: "<<diff.count()<<std::endl; 
   
    return 0;
}

 