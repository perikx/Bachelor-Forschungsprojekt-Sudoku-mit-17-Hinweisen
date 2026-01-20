#include <iostream>
#include <vector>
#include <string>
#include <algorithm>

// BACKTRACKING SOLVER

// Returns the index of the best cell to try next (fewest candidates), or -1 if full
int get_best_cell(const int* grid) {
    int best_cell = -1;
    int min_candidates = 10;

    for (int i = 0; i < 81; ++i) {
        if (grid[i] != 0) continue;

        int candidates = 0;
        int r = i / 9; 
        int c = i % 9;
        int blk = (r / 3) * 3 + (c / 3);

        // Quick check for candidates
        for (int val = 1; val <= 9; ++val) {
            bool possible = true;
            for (int k = 0; k < 9; ++k) {
                // Check Row, Col, Block
                if (grid[r * 9 + k] == val) { possible = false; break; }
                if (grid[k * 9 + c] == val) { possible = false; break; }
                
                int br = (blk / 3) * 3 + k / 3;
                int bc = (blk % 3) * 3 + k % 3;
                if (grid[br * 9 + bc] == val) { possible = false; break; }
            }
            if (possible) candidates++;
        }

        if (candidates == 0) return -2; // Dead end (impossible)
        if (candidates < min_candidates) {
            min_candidates = candidates;
            best_cell = i;
            if (min_candidates == 1) break; // Optimization: Found a naked single
        }
    }
    return best_cell;
}

bool solve(int* grid) {
    int cell = get_best_cell(grid);
    
    // Base Case: Grid full -> Solved!
    if (cell == -1) return true;
    // Base Case: Impossible path
    if (cell == -2) return false;

    int r = cell / 9; 
    int c = cell % 9;
    int blk = (r / 3) * 3 + (c / 3);

    for (int val = 1; val <= 9; ++val) {
        // Check safety
        bool safe = true;
        for (int k = 0; k < 9; ++k) {
            if (grid[r * 9 + k] == val) { safe = false; break; }
            if (grid[k * 9 + c] == val) { safe = false; break; }
            int br = (blk / 3) * 3 + k / 3;
            int bc = (blk % 3) * 3 + k % 3;
            if (grid[br * 9 + bc] == val) { safe = false; break; }
        }

        if (safe) {
            grid[cell] = val;
            if (solve(grid)) return true;
            grid[cell] = 0; // Backtrack
        }
    }
    return false;
}

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(NULL);

    std::string line;
    while (std::cin >> line) {
        if (line.length() < 81) continue;

        int grid[81];
        
        // Parse String to Int Array
        for (int i = 0; i < 81; ++i) {
            char c = line[i];
            if (c >= '1' && c <= '9') grid[i] = c - '0';
            else grid[i] = 0;
        }

        // Solve
        if (solve(grid)) {
            for (int i = 0; i < 81; ++i) std::cout << grid[i];
            std::cout << "\n";
        } else {
            std::cerr << "No solution found for: " << line.substr(0, 81) << "\n";
        }
    }
    return 0;
}