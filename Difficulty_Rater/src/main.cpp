#include "DifficultyRater.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>
#include <map>

int main(int argc, char* argv[]) {
    std::string input_path  = "../../17_Clue_Search/data/17_Clue_Puzzles.txt";
    std::string output_path = "../results.csv";

    if (argc >= 2) input_path  = argv[1];
    if (argc >= 3) output_path = argv[2];

    // ── Read puzzles ─────────────────────────────────────────────
    std::ifstream in(input_path);
    if (!in) {
        std::cerr << "Error: cannot open " << input_path << "\n";
        return 1;
    }

    std::vector<std::string> puzzles;
    std::string line;
    while (std::getline(in, line)) {
        // Extract first 81 chars, replace '.' and '0' with '0' internally
        if (line.size() < 81) continue;
        std::string p = line.substr(0, 81);
        // Normalize: dots → '0'
        for (char& ch : p) if (ch == '.') ch = '0';
        puzzles.push_back(p);
    }
    in.close();

    std::cout << "Loaded " << puzzles.size() << " puzzles.\n";

    // ── Rate all puzzles ─────────────────────────────────────────
    std::ofstream out(output_path);
    out << "index,ser_rating,hardest_technique,steps,bottlenecks,dependency,mean_solvable,solved\n";

    DifficultyRater rater;

    // Statistics
    std::map<std::string, int> technique_dist;
    int solved_count = 0;
    int total = puzzles.size();

    auto t0 = std::chrono::steady_clock::now();

    for (int i = 0; i < total; ++i) {
        auto result = rater.rate(puzzles[i]);

        std::string tech = technique_name(result.hardest_technique);
        technique_dist[tech]++;
        if (result.solved) solved_count++;

        out << i << ","
            << std::fixed << std::setprecision(1) << result.ser_rating << ","
            << tech << ","
            << result.total_steps << ","
            << result.bottleneck_count << ","
            << std::setprecision(4) << result.dependency << ","
            << std::setprecision(4) << result.mean_solvable << ","
            << (result.solved ? "true" : "false") << "\n";

        // Progress
        if ((i + 1) % 5000 == 0 || i + 1 == total) {
            auto t1 = std::chrono::steady_clock::now();
            double elapsed = std::chrono::duration<double>(t1 - t0).count();
            double rate = (i + 1) / elapsed;
            std::cout << "\r[" << (i+1) << "/" << total << "]  "
                      << std::fixed << std::setprecision(0)
                      << rate << " puzzles/sec  "
                      << std::setprecision(1) << elapsed << "s elapsed" << std::flush;
        }
    }
    std::cout << "\n\n";
    out.close();

    // ── Print summary ────────────────────────────────────────────
    auto t1 = std::chrono::steady_clock::now();
    double elapsed = std::chrono::duration<double>(t1 - t0).count();

    std::cout << "═══════════════════════════════════════════\n";
    std::cout << "  RESULTS  (" << total << " puzzles in "
              << std::fixed << std::setprecision(2) << elapsed << "s)\n";
    std::cout << "═══════════════════════════════════════════\n";
    std::cout << "Solved by our techniques: " << solved_count
              << " / " << total << " ("
              << std::setprecision(1) << (100.0 * solved_count / total) << "%)\n\n";

    std::cout << "Difficulty distribution (hardest technique needed):\n";
    for (auto& [tech, count] : technique_dist) {
        double pct = 100.0 * count / total;
        std::cout << "  " << std::setw(25) << std::left << tech
                  << std::right << std::setw(6) << count
                  << "  (" << std::setprecision(1) << std::setw(5) << pct << "%)\n";
    }

    std::cout << "\nResults written to: " << output_path << "\n";
    return 0;
}
