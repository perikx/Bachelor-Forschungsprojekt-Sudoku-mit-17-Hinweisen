#include <iostream>
#include <vector>
#include <fstream>
#include <future>
#include <atomic>
#include <mutex>
#include <set>
#include "Sudoku.hpp"
#include "BandGenerator.hpp"
#include "dll_interface.h"

void printProgressBar(int current, int total) {
    float progress = (float)current / total;
    int barWidth = 50;
    std::cout << "[";
    int pos = barWidth * progress;
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) std::cout << "=";
        else if (i == pos) std::cout << ">";
        else std::cout << " ";
    }
    std::cout << "] " << int(progress * 100.0) << " % (" << current << "/" << total << " Bänder)\r";
    std::cout.flush();
}

int main() {
    BandGenerator generator;
    std::vector<std::vector<int>> bands = generator.generateBands();
    int total_bands = bands.size();

    // Checkpoint laden
    std::set<int> completed_bands;
    std::ifstream checkIn("checkpoint.txt");
    int id;
    while (checkIn >> id) completed_bands.insert(id);
    checkIn.close();

    std::atomic<int> processed_count{ (int)completed_bands.size() };
    std::atomic<int> puzzles_found{ 0 };
    std::mutex file_mutex;
    std::ofstream outFile("found_puzzles.txt", std::ios::app);
    std::ofstream checkOut("checkpoint.txt", std::ios::app);

    std::cout << "Starte Suche... " << completed_bands.size() << " Bänder bereits übersprungen.\n";

    std::vector<std::future<void>> tasks;
    for (int i = 0; i < total_bands; ++i) {
        if (completed_bands.count(i)) continue;

        tasks.emplace_back(std::async(std::launch::async, [&, i]() {
            Sudoku s;
            for (size_t j = 0; j < 27; ++j) s.setCell(j, bands[i][j]);

            s.findAllSolutionsStream([&](const std::array<int, 81>& solution) {
                char current[81], minlex[81];
                for (int k = 0; k < 81; ++k) current[k] = (char)solution[k];

                if (SkbGridMin(current, minlex) == 1) { // Nur ED Sudokus
                    long long grid_id;
                    if (SkvGetIDGrid(minlex, &grid_id)) {
                        char puzzle17[81];
                        if (SkvGetN17(grid_id, puzzle17)) {
                            puzzles_found++;
                            std::lock_guard<std::mutex> lock(file_mutex);

                            // GridID und das Puzzle im 81-stelligen String-Format speichern
                            outFile << "GridID: " << grid_id << " | Puzzle: ";
                            for (int k = 0; k < 81; ++k) {
                                outFile << (puzzle17[k] == 0 ? '.' : (char)(puzzle17[k] + '0'));
                            }
                            outFile << "\n";
                            outFile.flush();
                        }

                    }
                }
            });

            // Band fertig
            {
                std::lock_guard<std::mutex> lock(file_mutex);
                checkOut << i << "\n";
                checkOut.flush();
                processed_count++;
                printProgressBar(processed_count.load(), total_bands);
            }
        }));
    }

    for (auto& t : tasks) t.get();
    std::cout << "\nFertig! " << puzzles_found.load() << " Puzzles verifiziert.\n";
    return 0;
}