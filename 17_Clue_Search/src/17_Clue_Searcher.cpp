#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17;   // Max clues

Searcher::Searcher(){}

void Searcher::init(){

    band_gen.init(raw_to_id_map,canonical_clues);
    // for(auto clues: canonical_clues) std::cout<< clues <<std::endl;
};

void Searcher::get_Unavoidables(const Grid& grid, std::vector<UnavoidableSet>& uas) {
    uas.clear();
    
    FindUnavoidableSetsUsingOneBand(grid.data(), uas, false);
    FindUnavoidableSetsUsingTwoOrMoreBands(grid.data(), uas, false);

    Grid grid_t;
    transposeGrid(grid,grid_t);

    FindUnavoidableSetsUsingOneBand(grid_t.data(), uas, true);
    FindUnavoidableSetsUsingTwoOrMoreBands(grid_t.data(), uas, true);


    // Cleanup logic
    if (!uas.empty()) {
        std::sort(uas.begin(), uas.end());
        auto last = std::unique(uas.begin(), uas.end());
        uas.erase(last, uas.end());
    }
}


//Spiegelt ein Grid an der diagonalen
 void Searcher::transposeGrid(const Grid& g, Grid& out) {
    for (int r = 0; r < 9; ++r) {
        const uint8_t* src = g.data() + r * 9;
        out[r]      = src[0]; out[r + 9]  = src[1]; out[r + 18] = src[2];
        out[r + 27] = src[3]; out[r + 36] = src[4]; out[r + 45] = src[5];
        out[r + 54] = src[6]; out[r + 63] = src[7]; out[r + 72] = src[8];
    }
}

// --- SEARCH ---
void Searcher::search() {
    std::cout << "Starting Full Search..." << std::endl;
    long total_pruned=0;

    std::cout << "Hardware Concurrency: " << omp_get_max_threads() << " Threads" << std::endl;
    for (int i = 342; i < 416; ++i) { // Testing range
        std::string filename = "solutions_band_" + std::to_string(i) + ".bin";
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) continue;

        std::vector<Grid> buffer;
        buffer.reserve(BUFFER_SIZE);
        bool done = false;
        long count_pruned=0;

        while (!done) {
            buffer.clear();
            Grid g;
            while (buffer.size() < BUFFER_SIZE) {
                if (readPacked(file, g)) buffer.push_back(g);
                else { done = true; break; }
            }
            if (buffer.empty()) break;

            #pragma omp parallel for reduction(+:count_pruned)
            for (size_t k = 0; k < buffer.size(); ++k) {
                const Grid& grid = buffer[k];

                // 1. Identify IDs
                Band b2, b3, s1, s2, s3;
                extractBand(grid, 1, b2); 
                extractBand(grid, 2, b3);
                
                extractStack(grid, 0, s1); 
                extractStack(grid, 1, s2); 
                extractStack(grid, 2, s3);

                int id_b2 = getBandID(b2); 
                int id_b3 = getBandID(b3);

                int id_s[3] = { getBandID(s1), getBandID(s2), getBandID(s3) };

                // 2. Simple Sum Filter (Fastest)
                int cost_b1 = canonical_clues[i];
                int cost_b2 = canonical_clues[id_b2];
                int cost_b3 = canonical_clues[id_b3];

                int minClues_bands=cost_b1 + cost_b2 + cost_b3;

                int cost_s1 = canonical_clues[id_s[0]];
                int cost_s2 = canonical_clues[id_s[1]];
                int cost_s3 = canonical_clues[id_s[2]];

                int minClues_stacks=cost_s1 + cost_s2 + cost_s3;

                if (minClues_bands > CLUE_LIMIT || 
                    minClues_stacks> CLUE_LIMIT ) { 
                        count_pruned++; 
                        continue;
                    }

                /*
                Heuristik nicht benutzen
                
                int est_clues = estimate_difficulty(grid);
                if (est_clues > 21) {
                count_pruned++; 
                continue;
                }
                */
                
                //Berechnet die Uas in einem Grid
                std::vector<UnavoidableSet> uas;
                get_Unavoidables(grid,uas);

                //Todo 
                
            }
        }
        total_pruned+=count_pruned;
        std::cout << "File " << i << " Pruned: " << count_pruned << std::endl;
        std::cout << "-----------------------------" << std::endl;
    }

    std::cout << "Total pruned: " << total_pruned<< std::endl;
}

void Searcher::extractBand(const Grid& g, int bandIdx, Band& out)const{
if(bandIdx < 0 || bandIdx > 2) return;
std::memcpy(out.data(), g.data() + BAND_OFFSETS[bandIdx], 27);
};


void Searcher::extractStack(const Grid& g, int stackIdx, Band& out)const{
int col_start = stackIdx * 3;
    
    // Stack-Spalte 0 in Band-Zeile 0 schreiben
    // Stack-Spalte 1 in Band-Zeile 1
    // Stack-Spalte 2 in Band-Zeile 2
    for(int r=0; r<9; ++r) {
        out[r] = g[r*9 + col_start]; 
    }

    
    for(int r=0; r<9; ++r) {
        out[9 + r] = g[r*9 + col_start + 1]; 
    }

    for(int r=0; r<9; ++r) {
        out[18 + r] = g[r*9 + col_start + 2]; 
    }
};

//Relabeled ein Band auf die Standard Form
Band Searcher::relabelBand(const Band& input) const {
    std::array<uint8_t, 9> map; 
    Band output;

    // Erste Zeile (0-8) definiert das Mapping
    for(int i = 0; i < 9; ++i) {
        map[input[i] - 1] = i + 1; 
        output[i] = i + 1;         
    }

    for(int i = 9; i < 27; ++i) {
        output[i] = map[input[i] - 1]; 
    }
    
    return output;
}

//Get Band ID für minimal Check und zum prunen
 int Searcher::getBandID(const Band& b) const {
   Band rb=relabelBand(b);
    // Lookup
    auto it = raw_to_id_map.find(rb);
    if (it != raw_to_id_map.end()) return it->second;
    return -1; // Fallback, sollte nicht passieren bei vollständigen Bändern
}

bool Searcher::readPacked(std::ifstream& in, Grid& g) {
    char temp[41];
    
    // Lese 41 Bytes auf einmal
    if (!in.read(temp, 41)) {
        return false; // Fehler oder Dateiende
    }

    // Die ersten 40 Bytes enthalten je 2 Zahlen
    for(int i=0; i<40; ++i) {
        uint8_t byte = static_cast<uint8_t>(temp[i]);
        
        g[2*i] = (byte >> 4) & 0x0F;  
       
        g[2*i+1] = byte & 0x0F;      
    }

    // Das letzte Byte enthält nur die 81. Zahl (High Nibble)
    uint8_t lastByte = static_cast<uint8_t>(temp[40]);
    g[80] = (lastByte >> 4) & 0x0F;

    return true;
}

/*
Heuristic zum Prunen von Grids
*/
inline int Searcher::get_best_cell(const Grid& g) const {
    int best_cell = -1;
    int min_candidates = 10;
    
    for (int i = 0; i < 81; ++i) {
        if (g[i] != 0) continue;
        
        int candidates = 0;
        int r = i / 9; int c = i % 9;
        int blk = (r / 3) * 3 + (c / 3);
        
        for (int val = 1; val <= 9; ++val) {
            bool possible = true;
            for (int k = 0; k < 9; ++k) {
                if (g[r * 9 + k] == val) { possible = false; break; }
                if (g[k * 9 + c] == val) { possible = false; break; }
                
                int br = (blk / 3) * 3 + k / 3;
                int bc = (blk % 3) * 3 + k % 3;
                if (g[br * 9 + bc] == val) { possible = false; break; }
            }
            if (possible) candidates++;
        }
        
        if (candidates == 0) return -2; // Dead end
        if (candidates < min_candidates) {
            min_candidates = candidates;
            best_cell = i;
            if (min_candidates == 1) break; 
        }
    }
    return best_cell;
}

// Recursive Solver: Stops immediately if it finds 2 solutions
void Searcher::solve_unique_counter(Grid& g, int& solutions) const {
    if (solutions >= 2) return; 

    int cell = get_best_cell(g);
    if (cell == -1) { 
        solutions++; 
        return; 
    } // Solution found
    if (cell == -2) return; 

    int r = cell / 9; int c = cell % 9;
    int blk = (r / 3) * 3 + (c / 3);

    for (int val = 1; val <= 9; ++val) {
        bool possible = true;
        for (int k = 0; k < 9; ++k) {
            if (g[r * 9 + k] == val) { possible = false; break; }
            if (g[k * 9 + c] == val) { possible = false; break; }
            int br = (blk / 3) * 3 + k / 3;
            int bc = (blk % 3) * 3 + k % 3;
            if (g[br * 9 + bc] == val) { possible = false; break; }
        }

        if (possible) {
            g[cell] = val;
            solve_unique_counter(g, solutions);
            g[cell] = 0; // Backtrack
            if (solutions >= 2) return;
        }
    }
}

int Searcher::estimate_difficulty(const Grid& g) const {
    Grid temp = g; 
    int clues_left = 81;

    for (int i = 0; i < 81; ++i) {
        int val = temp[i];
        
       
        if (val == 0) { 
            clues_left--; 
            continue; 
        }

        // 1. Remove the clue
        temp[i] = 0;
        
        // 2. Check Uniqueness
        int solutions = 0;
        solve_unique_counter(temp, solutions);

        if (solutions != 1) {
            // Put it back
            temp[i] = val; 
        } else {
            // discard the clue
            clues_left--; 
        }
    }
    return clues_left;
}