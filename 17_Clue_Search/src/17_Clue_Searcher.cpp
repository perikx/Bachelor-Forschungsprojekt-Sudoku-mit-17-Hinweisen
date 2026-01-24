#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17; // Max clues

Searcher::Searcher() {}

void Searcher::init()
{
    band_gen.init(raw_to_id_map, canonical_clues, minirow_uas);
    // for(int i=0;i<canonical_clues.size();i++) std::cout<<"Band "<< i << "minClues"<< canonical_clues[i] <<std::endl;
};


// -------------------------------------------------------------------------
// NEW: Helper to find connected components of UAs
// -------------------------------------------------------------------------
void get_components(const std::vector<UnavoidableSet>& uas, 
                    std::vector<std::vector<UnavoidableSet>>& components) 
{
    int n = uas.size();
    std::vector<int> parent(n);
    std::iota(parent.begin(), parent.end(), 0);

    // Union-Find find function
    auto find_set = [&](int i) {
        int root = i;
        while (root != parent[root]) root = parent[root];
        int curr = i;
        while (curr != root) { int next = parent[curr]; parent[curr] = root; curr = next; }
        return root;
    };

    // Union-Find union function
    auto union_sets = [&](int i, int j) {
        int root_i = find_set(i);
        int root_j = find_set(j);
        if (root_i != root_j) parent[root_i] = root_j;
    };

    // 1. Build adjacency based on shared cells
    // Map cell_index -> list of UA indices that contain it
    std::map<int, std::vector<int>> cell_to_uas;
    for(int i=0; i<n; ++i) {
        for(int k=0; k<81; ++k) {
            if(uas[i].mask.test(k)) {
                cell_to_uas[k].push_back(i);
            }
        }
    }

    // 2. Union UAs that share a cell
    for(auto const& [cell, ua_indices] : cell_to_uas) {
        for(size_t k = 1; k < ua_indices.size(); ++k) {
            union_sets(ua_indices[0], ua_indices[k]);
        }
    }

    // 3. Group by root
    std::map<int, std::vector<UnavoidableSet>> groups;
    for(int i=0; i<n; ++i) {
        groups[find_set(i)].push_back(uas[i]);
    }

    for(auto& kv : groups) {
        components.push_back(std::move(kv.second));
    }
}

// -------------------------------------------------------------------------
// NEW: Superset Pruning (The "Community" Optimization)
// Removes any UA that completely contains another UA (it is redundant).
// -------------------------------------------------------------------------
void prune_supersets(std::vector<UnavoidableSet>& uas) {
    if (uas.empty()) return;
    
    // Sort by size so we process small ones first
    std::sort(uas.begin(), uas.end(), [](const UnavoidableSet& a, const UnavoidableSet& b){
        return a.size() < b.size();
    });

    std::vector<UnavoidableSet> pruned;
    pruned.reserve(uas.size());

    for (const auto& candidate : uas) {
        bool is_redundant = false;
        // Check if 'candidate' is a superset of any existing 'keeper'
        // Since we sorted by size, keepers are smaller or equal.
        for (const auto& keeper : pruned) {
            // Check if keeper is subset of candidate: (keeper & ~candidate) == 0
            if ((keeper.mask & ~candidate.mask).none()) {
                is_redundant = true;
                break;
            }
        }
        if (!is_redundant) {
            pruned.push_back(candidate);
        }
    }
    uas = std::move(pruned);
}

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

void Searcher::get_Minirows_Uas(const int band_ids[3], const int stack_ids[3], std::vector<UnavoidableSet> &uas)
{
    uas.clear();

    // =========================================================
    // 1. PROCESS BANDS (Horizontal)
    // =========================================================
    // Band 0: Rows 0-2 (Indices 0-26)   -> Offset +0
    // Band 1: Rows 3-5 (Indices 27-53)  -> Offset +27
    // Band 2: Rows 6-8 (Indices 54-80)  -> Offset +54

    for (int b = 0; b < 3; ++b)
    {
        int id = band_ids[b];
        if (id < 0 || id >= 416)
            continue; // Safety

        const auto &lookup_sets = minirow_uas[id];

        if (b == 0)
        {
            // Band 0 is already at indices 0-26. Fast copy.
            uas.insert(uas.end(), lookup_sets.begin(), lookup_sets.end());
        }
        else
        {
            // Band 1 & 2 need bit-shifting
            int shift = b * 27;
            for (const auto &ua : lookup_sets)
            {
                UnavoidableSet shifted_ua = ua;
                shifted_ua.mask <<= shift; // std::bitset shift
                uas.push_back(shifted_ua);
            }
        }
    }

    // =========================================================
    // 2. PROCESS STACKS (Vertical)
    // =========================================================
    // Stacks are technically "Transposed Bands".
    // The lookup table stores them as if they were horizontal (Rows 0-2).
    // We must map indices:
    // Canonical Row (0-2) -> Grid Column in Stack (StackIdx*3 + r)
    // Canonical Col (0-8) -> Grid Row (0-8)

    for (int s = 0; s < 3; ++s)
    {
        int id = stack_ids[s];
        if (id < 0 || id >= 416)
            continue;

        const auto &lookup_sets = minirow_uas[id];

        // Pre-calculate column base for this stack (0, 3, or 6)
        int col_base = s * 3;

        for (const auto &ua : lookup_sets)
        {
            UnavoidableSet transformed_ua;
            transformed_ua.mask.reset(); // Empty mask

            // Iterate through the bits set in the canonical (horizontal) UA
            // Since canonical UAs are only in indices 0-26, we scan those.

            // Optimization: traverse only set bits if possible,
            // but for bitset<81>, iterating 0-26 is fast enough.
            for (int k = 0; k < 27; ++k)
            {
                if (ua.HasClue(k))
                {
                    // Decode Canonical Position
                    int r_canon = k / 9; // 0..2
                    int c_canon = k % 9; // 0..8

                    // Map to Vertical Grid Position
                    // Canonical Row becomes Column offset
                    // Canonical Col becomes Grid Row
                    int grid_row = c_canon;
                    int grid_col = col_base + r_canon;

                    int grid_idx = grid_row * 9 + grid_col;
                    transformed_ua.AddClue(grid_idx);
                }
            }
            uas.push_back(transformed_ua);
        }
    }

    // Cleanup logic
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

                std::vector<UnavoidableSet> minirows;
                get_Minirows_Uas(b_id, s_id, minirows);

                prune_supersets(minirows);


                int minirowClues = solve_mhs(minirows);

                if (minirowClues > CLUE_LIMIT)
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

int Searcher::solve_mhs(const std::vector<UnavoidableSet> &uas)
{
    // Start with the upper bound (anything > 17 is a fail)
    int min_clues = CLUE_LIMIT + 1; 
    std::bitset<81> current_clues;  

    // Sort UAs by size (smallest first). 
    // Branching on small sets first makes the tree much shallower.
    std::vector<UnavoidableSet> sorted_uas = uas;
    std::sort(sorted_uas.begin(), sorted_uas.end(), 
        [](const UnavoidableSet& a, const UnavoidableSet& b) {
            return a.size() < b.size();
        });

    mhs_backtrack(sorted_uas, current_clues, 0, min_clues);
    return min_clues;
}

// ---------------------------------------------------------
// STANDARD BACKTRACKER (No complex IDs)
// ---------------------------------------------------------
void Searcher::mhs_backtrack(const std::vector<UnavoidableSet> &uas,
                             std::bitset<81> current_clues,
                             int count,
                             int &min_count)
{
    // 1. GLOBAL PRUNE
    if (count >= min_count) return;

    // 2. GREEDY DISJOINT LOWER BOUND
    // If we have N sets that don't share ANY cells with each other,
    // we strictly need at least N clues to hit them.
    int heuristic = 0;
    std::bitset<81> used_cells = current_clues; // Treat current clues as 'used'

    for (const auto& ua : uas) {
        // If set is not hit yet...
        if ((ua.mask & current_clues).none()) {
            // AND it doesn't overlap with other sets we counted for this heuristic...
            if ((ua.mask & used_cells).none()) {
                heuristic++;
                used_cells |= ua.mask; // Mark these cells as consumed
            }
        }
    }

    // 3. APPLY LOWER BOUND
    if (count + heuristic >= min_count) return;

    // ---------------------------------------------------
    // BRANCHING
    // ---------------------------------------------------
    int best_set_idx = -1;
    size_t min_size = 999;

    // Pick the smallest unhit set to branch on
    for (size_t i = 0; i < uas.size(); ++i) {
        if ((uas[i].mask & current_clues).none()) {
            size_t sz = uas[i].size();
            if (sz < min_size) {
                min_size = sz;
                best_set_idx = (int)i;
                if (min_size == 1) break; // Optimization: Must pick this cell
            }
        }
    }

    if (best_set_idx == -1) {
        // All sets hit! We found a solution better than min_count.
        min_count = count;
        return;
    }

    // Branch on every cell of the target UA
    const std::bitset<81> &target_ua = uas[best_set_idx].mask;
    for (int bit = 0; bit < 81; ++bit) {
        if (target_ua.test(bit)) {
            current_clues.set(bit);
            mhs_backtrack(uas, current_clues, count + 1, min_count);
            current_clues.reset(bit);
            
            // Optimization: If we found a solution that adds just 1 clue, 
            // we can't possibly beat it in this branch (cost increases by 1).
            if (min_count <= count + 1) return; 
        }
    }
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

// Get Band ID für minimal Check und zum prunen
int Searcher::getBandID(const Band &b) const
{
    Band rb = relabelBand(b);
    // Lookup
    auto it = raw_to_id_map.find(rb);
    if (it != raw_to_id_map.end())
        return it->second;
    return -1; // Fallback, sollte nicht passieren bei vollständigen Bändern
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