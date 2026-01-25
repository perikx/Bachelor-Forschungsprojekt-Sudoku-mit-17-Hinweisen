#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17; // Max clues

Searcher::Searcher() {}

void Searcher::init()
{
    band_gen.init(raw_to_id_map, canonical_clues,band_uas);
    // for(int i=0;i<canonical_clues.size();i++) std::cout<<"Band "<< i << "minClues"<< canonical_clues[i] <<std::endl;
};


void Searcher::get_Unavoidables(const Grid &grid, std::vector<UnavoidableSet> &uas)
{
    uas.clear();

    FindUnavoidableSetsUsingOneBand(grid.data(), uas, false);
    FindUnavoidableSetsUsingTwoOrMoreBands(grid.data(), uas, false);

    Grid grid_t;
    transposeGrid(grid, grid_t);

    FindUnavoidableSetsUsingOneBand(grid_t.data(), uas, true);
    FindUnavoidableSetsUsingTwoOrMoreBands(grid_t.data(), uas, true);

    // Cleanup logic
    if (!uas.empty())
    {
        std::sort(uas.begin(), uas.end());
        auto last = std::unique(uas.begin(), uas.end());
        uas.erase(last, uas.end());
    }

    for (auto &ua : uas) {
            if (ua.cells.empty()) {
                ua.SyncCells();
            }
        }
}

// Spiegelt ein Grid an der diagonalen
void Searcher::transposeGrid(const Grid &g, Grid &out)
{
    for (int r = 0; r < 9; ++r)
    {
        const uint8_t *src = g.data() + r * 9;
        out[r] = src[0];
        out[r + 9] = src[1];
        out[r + 18] = src[2];
        out[r + 27] = src[3];
        out[r + 36] = src[4];
        out[r + 45] = src[5];
        out[r + 54] = src[6];
        out[r + 63] = src[7];
        out[r + 72] = src[8];
    }
}

void Searcher::get_band_Uas(const Grid &grid, std::vector<UnavoidableSet> &uas)
{
    uas.clear();

    // -------------------------------------------------------
    // 1. Process Horizontal Bands (Using BAND_OFFSETS)
    // -------------------------------------------------------
    for (int b = 0; b < 3; ++b)
    {
        Band band;
        extractBand(grid, b, band);

        // Retrieve pre-calculated UAs (indices 0..26)
        const std::vector<UnavoidableSet>& found_uas = getBand_uas(band);

        // Use your global constant
        int offset = BAND_OFFSETS[b]; 

        for (const auto &ua : found_uas)
        {
            UnavoidableSet shifted_ua;
            
            shifted_ua.mask = ua.mask << offset;

            shifted_ua.cells.reserve(ua.cells.size());
            for (int cell_idx : ua.cells) {
                shifted_ua.cells.push_back(cell_idx + offset);
            }

            uas.push_back(shifted_ua);
        }
    }

    // -------------------------------------------------------
    // 2. Process Vertical Stacks (Cols 0-2, 3-5, 6-8)
    // -------------------------------------------------------
    for (int s = 0; s < 3; ++s)
    {
        Band stack;
        extractStack(grid, s, stack); // Extracts vertical cols into horizontal Band rows

        const std::vector<UnavoidableSet>& found_uas = getBand_uas(stack);

        int col_start = s * 3;

        for (const auto &ua : found_uas)
        {
            UnavoidableSet vert_ua;
            vert_ua.cells.reserve(ua.cells.size());

            for (int k : ua.cells)
            {

                int b_row_idx = k / 9; // 0, 1, or 2 (Relative Column in Stack)
                int b_col_idx = k % 9; // 0..8 (Row in Grid)

                // Transpose Logic
                int grid_row = b_col_idx;             
                int grid_col = col_start + b_row_idx; 

                int grid_idx = grid_row * 9 + grid_col;

                vert_ua.mask.set(grid_idx);
                vert_ua.cells.push_back(grid_idx);
            }

            // Sort cells for consistent canonical processing later
            std::sort(vert_ua.cells.begin(), vert_ua.cells.end());

            uas.push_back(vert_ua);
        }
    }

    // -------------------------------------------------------
    // 3. Sort and Deduplicate
    // -------------------------------------------------------
    if (!uas.empty())
    {
        std::sort(uas.begin(), uas.end());
        auto last = std::unique(uas.begin(), uas.end());
        uas.erase(last, uas.end());
    }
}

// --- SEARCH ---
void Searcher::search()
{
    std::cout << "Starting Full Search..." << std::endl;
    long total_pruned = 0;

    std::cout << "Hardware Concurrency: " << omp_get_max_threads() << " Threads" << std::endl;
    for (int i = -1; i < 416; ++i)
    {
        std::string filename = "solutions_band_" + std::to_string(i) + ".bin";
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open())
            continue;

        std::vector<Grid> buffer;
        buffer.reserve(BUFFER_SIZE);
        bool done = false;
        long count_pruned = 0;

        while (!done)
        {
            buffer.clear();
            Grid g;
            while (buffer.size() < BUFFER_SIZE)
            {
                if (readPacked(file, g))
                    buffer.push_back(g);
                else
                {
                    done = true;
                    break;
                }
            }
            if (buffer.empty())
                break;

#pragma omp parallel for reduction(+ : count_pruned)
            for (size_t k = 0; k < buffer.size(); ++k)
            {
                const Grid &grid = buffer[k];

                // 1. Identify IDs
                Band b1,b2, b3, s1, s2, s3;
                extractBand(grid, 0, b1);
                extractBand(grid, 1, b2);
                extractBand(grid, 2, b3);

                extractStack(grid, 0, s1);
                extractStack(grid, 1, s2);
                extractStack(grid, 2, s3);

                int b_id[] = {getBandID(b1), getBandID(b2), getBandID(b3)};

                int s_id[] = {getBandID(s1), getBandID(s2), getBandID(s3)};

                int cost_b1 = canonical_clues[b_id[0]];
                int cost_b2 = canonical_clues[b_id[1]];
                int cost_b3 = canonical_clues[b_id[2]];

                int minClues_bands = cost_b1 + cost_b2 + cost_b3;

                int cost_s1 = canonical_clues[s_id[0]];
                int cost_s2 = canonical_clues[s_id[1]];
                int cost_s3 = canonical_clues[s_id[2]];

                int minClues_stacks = cost_s1 + cost_s2 + cost_s3;

                if (minClues_bands > CLUE_LIMIT ||
                    minClues_stacks > CLUE_LIMIT)
                {
                    count_pruned++;
                    continue;
                }

                std::vector<UnavoidableSet> small_uas;
                get_band_Uas(grid,small_uas);


                if (solve_mhs(small_uas))
                {
                    count_pruned++;
                    continue;
                }

                /*
                std::cout<<"--------------------------"<<std::endl;
                std::cout<< "Uas size " << uas.size()<< std::endl;
                std::cout<<"minirow Uas size "<< minirows.size()<<std::endl;
                std::cout<<"--------------------------"<<std::endl;
                */
            }
        }
        total_pruned += count_pruned;
        std::cout << "File " << i << " Pruned: " << count_pruned << std::endl;
        std::cout << "-----------------------------" << std::endl;
    }

    std::cout << "Total pruned: " << total_pruned << std::endl;
}

// Wrapper: Returns TRUE if the grid SURVIVES (MHS <= 17)
bool Searcher:: solve_mhs(const std::vector<UnavoidableSet> &uas)
{
    std::bitset<81> current_clues;    
    // Start the search.
    return mhs_backtrack(uas, current_clues, 0);
}

bool Searcher::mhs_backtrack(const std::vector<UnavoidableSet> &uas,
                                   std::bitset<81> current_clues,
                                   int count)
{
    // ---------------------------------------------------------
    // 1. HARD LIMIT (Prune immediately if > 17)
    // ---------------------------------------------------------
    if (count > CLUE_LIMIT) return false;

    // ---------------------------------------------------------
    // 2. ANALYZE STATE & CALCULATE LOWER BOUND
    // ---------------------------------------------------------
    int best_set_idx = -1;
    size_t min_size = 999;
    
    // We store indices of ALL active sets to help with Move Ordering later.
    // Using a static/thread_local vector prevents allocation overhead, 
    // but a local vector is safer for recursion parallelization.
    std::vector<int> active_indices;
    active_indices.reserve(uas.size());

    // GREEDY DISJOINT SET HEURISTIC (The "Clique" Bound)
    // We calculate this on the fly while finding the branching candidate.
    int heuristic = 0;
    std::bitset<81> heuristic_mask = current_clues; 

    for (size_t i = 0; i < uas.size(); ++i) {
        // If set is NOT hit...
        if ((uas[i].mask & current_clues).none()) {
            active_indices.push_back(i);

            // A. Find Smallest Set to Branch On
            size_t sz = uas[i].size();
            if (sz < min_size) {
                min_size = sz;
                best_set_idx = (int)i;
            }

            // B. Update Lower Bound (Greedy Packing)
            // If this set doesn't overlap with heuristic-consumed cells, we need a separate clue for it.
            if ((uas[i].mask & heuristic_mask).none()) {
                heuristic++;
                heuristic_mask |= uas[i].mask;
            }
        }
    }

    // ---------------------------------------------------------
    // 3. BASE CASES
    // ---------------------------------------------------------
    
    // Success: No active sets remain. We found a hitting set <= 17.
    if (active_indices.empty()) return true;

    // Pruning: If currently used clues + strictly required disjoint clues > 17, give up.
    if (count + heuristic > CLUE_LIMIT) return false;

    // ---------------------------------------------------------
    // 4. BRANCHING WITH MOVE ORDERING
    // ---------------------------------------------------------
    
    // We branch on the cells of the SMALLEST unhit set (Min Branching Factor)
    // Use the .cells vector for fast iteration (no bitset scanning)
    std::vector<int> candidates = uas[best_set_idx].cells;

    // HEURISTIC: SORT CANDIDATES
    // Try cells that hit the MOST other active sets first.
    // This maximizes the chance of exiting early with 'true'.
    if (candidates.size() > 1) {
        std::sort(candidates.begin(), candidates.end(), 
            [&](int cell_a, int cell_b) {
                int score_a = 0;
                int score_b = 0;
                // Only check against sets that are currently ACTIVE
                for (int idx : active_indices) {
                    if (uas[idx].mask.test(cell_a)) score_a++;
                    if (uas[idx].mask.test(cell_b)) score_b++;
                }
                return score_a > score_b; // Descending order
            });
    }

    // Recursive loop
    for (int cell : candidates) {
        current_clues.set(cell);

        // If child returns true, we found a valid 17-clue (or less) set.
        // Bubble it up immediately!
        if (mhs_backtrack(uas, current_clues, count + 1)) {
            return true; 
        }

        current_clues.reset(cell); // Backtrack
    }

    // If we tried all cells in the unavoidable set and none led to a solution <= 17...
    return false;
}


void Searcher::extractBand(const Grid &g, int bandIdx, Band &out) const
{
    if (bandIdx < 0 || bandIdx > 2)
        return;
    std::memcpy(out.data(), g.data() + BAND_OFFSETS[bandIdx], 27);
};

void Searcher::extractStack(const Grid &g, int stackIdx, Band &out) const
{
    int col_start = stackIdx * 3;

    // Stack-Spalte 0 in Band-Zeile 0 schreiben
    // Stack-Spalte 1 in Band-Zeile 1
    // Stack-Spalte 2 in Band-Zeile 2
    for (int r = 0; r < 9; ++r)
    {
        out[r] = g[r * 9 + col_start];
    }

    for (int r = 0; r < 9; ++r)
    {
        out[9 + r] = g[r * 9 + col_start + 1];
    }

    for (int r = 0; r < 9; ++r)
    {
        out[18 + r] = g[r * 9 + col_start + 2];
    }
};

// Relabeled ein Band auf die Standard Form
Band Searcher::relabelBand(const Band &input) const
{
    std::array<uint8_t, 9> map;
    Band output;

    for (int i = 0; i < 9; ++i)
    {
        map[input[i] - 1] = i + 1;
        output[i] = i + 1;
    }

    for (int i = 9; i < 27; ++i)
    {
        output[i] = map[input[i] - 1];
    }

    return output;
}

int Searcher::getBandID(const Band &b) const
{
    Band rb = relabelBand(b);
    // Lookup
    auto it = raw_to_id_map.find(rb);
    if (it != raw_to_id_map.end())
        return it->second;
    return -1; // Fallback, sollte nicht passieren bei vollständigen Bändern
}

std::vector<UnavoidableSet> Searcher::getBand_uas(const Band &b) const
{
    Band rb = relabelBand(b);
    // Lookup
    auto it = band_uas.find(rb);
    if (it != band_uas.end())
        return it->second;
    return {};    
}

bool Searcher::readPacked(std::ifstream &in, Grid &g)
{
    char temp[41];

    // Lese 41 Bytes auf einmal
    if (!in.read(temp, 41))
    {
        return false; // Fehler oder Dateiende
    }

    // Die ersten 40 Bytes enthalten je 2 Zahlen
    for (int i = 0; i < 40; ++i)
    {
        uint8_t byte = static_cast<uint8_t>(temp[i]);

        g[2 * i] = (byte >> 4) & 0x0F;

        g[2 * i + 1] = byte & 0x0F;
    }

    // Das letzte Byte enthält nur die 81. Zahl (High Nibble)
    uint8_t lastByte = static_cast<uint8_t>(temp[40]);
    g[80] = (lastByte >> 4) & 0x0F;

    return true;
}

/*
Heuristic zum Prunen von Grids
*/
inline int Searcher::get_best_cell(const Grid &g) const
{
    int best_cell = -1;
    int min_candidates = 10;

    for (int i = 0; i < 81; ++i)
    {
        if (g[i] != 0)
            continue;

        int candidates = 0;
        int r = i / 9;
        int c = i % 9;
        int blk = (r / 3) * 3 + (c / 3);

        for (int val = 1; val <= 9; ++val)
        {
            bool possible = true;
            for (int k = 0; k < 9; ++k)
            {
                if (g[r * 9 + k] == val)
                {
                    possible = false;
                    break;
                }
                if (g[k * 9 + c] == val)
                {
                    possible = false;
                    break;
                }

                int br = (blk / 3) * 3 + k / 3;
                int bc = (blk % 3) * 3 + k % 3;
                if (g[br * 9 + bc] == val)
                {
                    possible = false;
                    break;
                }
            }
            if (possible)
                candidates++;
        }

        if (candidates == 0)
            return -2; // Dead end
        if (candidates < min_candidates)
        {
            min_candidates = candidates;
            best_cell = i;
            if (min_candidates == 1)
                break;
        }
    }
    return best_cell;
}

// Recursive Solver: Stops immediately if it finds 2 solutions
void Searcher::solve_unique_counter(Grid &g, int &solutions) const
{
    if (solutions >= 2)
        return;

    int cell = get_best_cell(g);
    if (cell == -1)
    {
        solutions++;
        return;
    } // Solution found
    if (cell == -2)
        return;

    int r = cell / 9;
    int c = cell % 9;
    int blk = (r / 3) * 3 + (c / 3);

    for (int val = 1; val <= 9; ++val)
    {
        bool possible = true;
        for (int k = 0; k < 9; ++k)
        {
            if (g[r * 9 + k] == val)
            {
                possible = false;
                break;
            }
            if (g[k * 9 + c] == val)
            {
                possible = false;
                break;
            }
            int br = (blk / 3) * 3 + k / 3;
            int bc = (blk % 3) * 3 + k % 3;
            if (g[br * 9 + bc] == val)
            {
                possible = false;
                break;
            }
        }

        if (possible)
        {
            g[cell] = val;
            solve_unique_counter(g, solutions);
            g[cell] = 0; // Backtrack
            if (solutions >= 2)
                return;
        }
    }
}

int Searcher::estimate_difficulty(const Grid &g) const
{
    Grid temp = g;
    int clues_left = 81;

    for (int i = 0; i < 81; ++i)
    {
        int val = temp[i];

        if (val == 0)
        {
            clues_left--;
            continue;
        }

        // 1. Remove the clue
        temp[i] = 0;

        // 2. Check Uniqueness
        int solutions = 0;
        solve_unique_counter(temp, solutions);

        if (solutions != 1)
        {
            // Put it back
            temp[i] = val;
        }
        else
        {
            // discard the clue
            clues_left--;
        }
    }
    return clues_left;
}