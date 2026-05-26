#include "17_Clue_Searcher.hpp"
#include <iostream>
#include <chrono>
#include <string>

int main(int argc, char* argv[]) {

    Searcher searcher;

    std::cout << "=== 17-Clue Searcher ===" << std::endl;
    auto start = std::chrono::high_resolution_clock::now();

    bool do_sample = (argc > 1 && std::string(argv[1]) == "--sample");

    if (do_sample) {
        searcher.sample();
    } else {
        searcher.search();
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    std::cout << "Total time elapsed: " << diff.count() << "s" << std::endl;

    return 0;
}