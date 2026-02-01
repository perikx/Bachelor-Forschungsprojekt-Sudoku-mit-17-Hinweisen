#include "17_Clue_Searcher.hpp"
#include <omp.h>
#include <chrono>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17; // Max clues

Searcher::Searcher() {}



// Rückgabe: 0 = keine Lösung, 1 = genau eine, 2 = mehr als eine
int solve_count(int* grid, int count_limit = 2) {
    int row = -1, col = -1;
    bool isEmpty = false;
    for (int i = 0; i < 81; i++) {
        if (grid[i] == 0) {
            row = i / 9; col = i % 9;
            isEmpty = true;
            break;
        }
    }
    if (!isEmpty) return 1; // Eine Lösung gefunden

    int count = 0;
    for (int num = 1; num <= 9; num++) {
        // Schnell-Check: Darf num hier hin? (Zeile, Spalte, Box)
        bool safe = true;
        for(int k=0; k<9; k++) {
            if (grid[row*9 + k] == num || grid[k*9 + col] == num) { safe = false; break; }
        }
        if (safe) {
            int boxRow = row - row % 3;
            int boxCol = col - col % 3;
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 3; c++) {
                    if (grid[(boxRow + r) * 9 + (boxCol + c)] == num) { safe = false; break; }
                }
                if(!safe) break;
            }
        }

        if (safe) {
            grid[row * 9 + col] = num;
            count += solve_count(grid, count_limit - count);
            grid[row * 9 + col] = 0; // Backtrack
            if (count >= count_limit) return count; // Early exit
        }
    }
    return count;
}

void Searcher::init()
{
    band_gen.init(raw_to_id_map, canonical_clues);
    //for (int i = 0; i < canonical_clues.size(); i++)std::cout << "Band " << i << "minClues" << canonical_clues[i] << std::endl;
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

    if (!uas.empty())
    {
        std::sort(uas.begin(), uas.end(), [](const UnavoidableSet &a, const UnavoidableSet &b)
                  {
            if (a.size() != b.size()) 
                return a.size() < b.size();
            return a < b; });
        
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

int Searcher::get_max_Clique(std::vector<UnavoidableSet> &uas)
{
    if (uas.empty())
        return 0;

    // 1. Working List: Indices of sets that are still valid candidates
    std::vector<int> candidates(uas.size());
    std::iota(candidates.begin(), candidates.end(), 0); // Fill 0, 1, 2...

    int clique_size = 0;

    // 2. Greedy Loop
    while (!candidates.empty())
    {
        clique_size++;

        int best_idx = -1;
        std::vector<int> best_score;

        for (int i : candidates)
        {
            std::vector<int> score(10, 0);

            for (int j : candidates)
            {
                if (i == j)
                    continue;

                // Check Intersection
                if (uas[i].isDisjointFrom(uas[j]))
                {
                    int sz = uas[j].size();

                    int score_idx = std::max(0, std::min(sz - 4, 9));
                    score[score_idx]++;
                }
            }

            if (best_idx == -1 || score > best_score)
            {
                best_score = score;
                best_idx = i;
            }
        }

        std::vector<int> next_candidates;
        next_candidates.reserve(candidates.size());

        for (int idx : candidates)
        {
            if (idx == best_idx)
                continue; 

            if (uas[idx].isDisjointFrom(uas[best_idx]))
            {
                next_candidates.push_back(idx);
            }
        }

        candidates = next_candidates;
    }

    return clique_size;
}

std::vector<UnavoidableSet> Searcher::get_small_Uas(std::vector<UnavoidableSet> &uas)
{
    std::vector<UnavoidableSet> small_uas;
    small_uas.reserve(uas.size()); // Pre-allocate memory to avoid reallocations

    for (const auto &ua : uas)
    {
        if (ua.size() <= 6)
        {
            small_uas.push_back(ua);
        }
    }

    return small_uas;
}

bool Searcher::has_unhit_clique(const std::vector<UnavoidableSet>& cliques, const UnavoidableSet& current_clues) const
{
    for (const auto& c : cliques)
    {
        if (c.isDisjointFrom(current_clues))
        {
            return true;
        }
    }
    return false;
}

// --- SEARCH ---
void Searcher::search()
{
    std::cout << "Starting Full Search..." << std::endl;
    long total_pruned = 0;
    long total_17_found = 0;
    long total_processed = 0;
    auto last_report = std::chrono::steady_clock::now();

    std::cout << "Hardware Concurrency: " << omp_get_max_threads() << " Threads" << std::endl;
    for (int i = 342; i <= 416; ++i)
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

            if (total_processed == 0) {
                std::cout << "Full search gestartet: erstes Grid wird jetzt untersucht." << std::endl;
            }

#pragma omp parallel for reduction(+ : count_pruned)
            for (size_t k = 0; k < buffer.size(); ++k)
            {
                const Grid &grid = buffer[k];

                // 1. Identify IDs
                Band b1, b2, b3, s1, s2, s3;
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

                std::vector<UnavoidableSet> uas;
                get_Unavoidables(grid, uas);

                if(get_max_Clique(uas)>CLUE_LIMIT){
                    count_pruned++;
                    continue;
                }
                if (Minimal_Hitting_Set(uas, grid)) {

                                // Wenn wir hier landen, wurde ein 17er gefunden und verifiziert!
                                // Zähler thread-safe erhöhen:
                                #pragma omp atomic
                            total_17_found++;

                            }
            }
            total_processed += static_cast<long>(buffer.size());
            auto now = std::chrono::steady_clock::now();
            if (now - last_report >= std::chrono::seconds(30)) {
                std::cout << "Processed grids: " << total_processed << std::endl;
                last_report = now;
            }
        }
        total_pruned += count_pruned;
        std::cout << "File " << i << " Pruned: " << count_pruned << std::endl;
        std::cout << "-----------------------------" << std::endl;
    }
    std::cout << "Total pruned: " << total_pruned << std::endl;
    std::cout << "Total 17 found: " << total_17_found << std::endl;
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

int Searcher::Minimal_Hitting_Set(std::vector<UnavoidableSet>& uas, const Grid& original_grid)
{
    UnavoidableSet current_clues;
    std::vector<UnavoidableSet> cliques_size_2;
    std::vector<UnavoidableSet> cliques_size_3;
    std::vector<UnavoidableSet> cliques_size_4;
    std::vector<UnavoidableSet> cliques_size_5;
    
    generateCliques(uas, cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5);

    // Grid weitergeben
    if (solve_mhs_recursive(uas,
                            cliques_size_2,
                            cliques_size_3,
                            cliques_size_4,
                            cliques_size_5,
                            current_clues,
                            0,
                            original_grid)) {
        return 1;
    }
    return 0;
}

/*
Pre generates Cliques/Higher Degree Unavoidable Sets um zu früher zu prunen

*/
void Searcher::generateCliques(std::vector<UnavoidableSet> &uas,
                               std::vector<UnavoidableSet> &cliques_size_2,
                               std::vector<UnavoidableSet> &cliques_size_3,
                               std::vector<UnavoidableSet> &cliques_size_4,
                               std::vector<UnavoidableSet> &cliques_size_5)
{
    size_t n = std::min<size_t>(uas.size(), 60);
    for (size_t i = 0; i < n; ++i)
    {

        for (size_t j = i + 1; j < n; ++j)
        {

            // Check if uas[i] and uas[j] are disjoint
            if (uas[i].isDisjointFrom(uas[j]))
            {

                // Combine them into a single "Degree 2" set
                UnavoidableSet c2 = uas[i].Union(uas[j]);
                cliques_size_2.push_back(c2);

                // 3. Loop k: Third element (Starts at j+1)
                for (size_t k = j + 1; k < n; ++k)
                {

                    // If k is disjoint from (i U j), its disjoint from both i and j.
                    if (c2.isDisjointFrom(uas[k]))
                    {

                        // FOUND SIZE 3 CLIQUE
                        UnavoidableSet c3 = c2.Union(uas[k]);
                        cliques_size_3.push_back(c3);

                        for (size_t l = k + 1; l < n; ++l)
                        {
                            if (c3.isDisjointFrom(uas[l]))
                            {

                                // FOUND SIZE 4 CLIQUE
                                UnavoidableSet c4 = c3.Union(uas[l]);
                                cliques_size_4.push_back(c4);

                                // 5. Loop m: Fifth element
                                for (size_t m = l + 1; m < n; ++m)
                                {
                                    if (c4.isDisjointFrom(uas[m]))
                                    {

                                        // FOUND SIZE 5 CLIQUE
                                        UnavoidableSet c5 = c4.Union(uas[m]);
                                        cliques_size_5.push_back(c5);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/*
 * REKURSIVER BACKTRACKING SOLVER
 * Strategie:
 * 1. Finde das erste Unavoidable Set, das noch NICHT von den aktuellen Hinweisen getroffen wurde.
 * 2. Pruning: Berechne eine untere Schranke (Lower Bound) mittels disjunkter Sets (Cliquen).
 * Wenn (aktuelle_hinweise + nötige_hinweise > 17), abbrechen.
 * 3. Branching: Probiere für jede Zelle im Ziel-Set, sie als Hinweis hinzuzufügen.
 */
bool Searcher::solve_mhs_recursive(const std::vector<UnavoidableSet>& uas,
                                   const std::vector<UnavoidableSet>& cliques_size_2,
                                   const std::vector<UnavoidableSet>& cliques_size_3,
                                   const std::vector<UnavoidableSet>& cliques_size_4,
                                   const std::vector<UnavoidableSet>& cliques_size_5,
                                   UnavoidableSet current_clues,
                                   int count,
                                   const Grid& original_grid) // <--- NEU
{
    // --- 1. Target Selection ---
    int target_idx = -1;
    for (size_t i = 0; i < uas.size(); ++i) {
        if (uas[i].isDisjointFrom(current_clues)) {
            target_idx = i;
            break;
        }
    }

    if (count >= 12 && has_unhit_clique(cliques_size_5, current_clues)) {
        return false;
    }
    if (count >= 13 && has_unhit_clique(cliques_size_4, current_clues)) {
        return false;
    }
    if (count >= 14 && has_unhit_clique(cliques_size_3, current_clues)) {
        return false;
    }
    if (count >= 15 && has_unhit_clique(cliques_size_2, current_clues)) {
        return false;
    }

    // --- BASISFALL & VERIFIKATION ---
    // Wenn target_idx == -1, haben wir alle bekannten Sets getroffen.
    // JETZT müssen wir prüfen, ob das Sudoku wirklich eindeutig ist.
    if (target_idx == -1) {

        int verify_grid[81];
        // Grid rekonstruieren: Nur die gesetzten Hinweise übernehmen
        current_clues.ForEachCell([&](int idx){
            verify_grid[idx] = original_grid[idx];
        });

        // Alle anderen Zellen auf 0 setzen (die ForEachCell oben erwischt nur die Clues)
        // Besserer Weg: Erst alles 0, dann füllen.
        std::fill(std::begin(verify_grid), std::end(verify_grid), 0);

        current_clues.ForEachCell([&](int idx){
            // Hier passiert die Magie: Wir holen den echten Wert (1-9) aus dem original_grid
            verify_grid[idx] = original_grid[idx];
        });

        // Der entscheidende Check:
        if (solve_count(verify_grid) == 1) {
            #pragma omp critical
            {
                std::cout << "FOUND 17-CLUE SUDOKU!" << std::endl;
                // Ausgabe des Grids zur späteren Analyse
                for(int k=0; k<81; k++) std::cout << verify_grid[k] << "";
                std::cout << std::endl;
            }
            return true; // ECHTER Erfolg
        }

        return false; // Falscher Alarm (Hitting Set passt, aber Sudoku hat 2 Lösungen)
    }

    // --- 2. Pruning ---
    int needed = 0;
    UnavoidableSet conflict_mask;
    for (size_t i = target_idx; i < uas.size(); ++i) {
        if (uas[i].isDisjointFrom(current_clues)) {
            if (uas[i].isDisjointFrom(conflict_mask)) {
                needed++;
                conflict_mask = conflict_mask.Union(uas[i]);
            }
        }
    }

    if (count + needed > CLUE_LIMIT) return false;

    // --- 3. Branching ---
    bool found = false;
    uas[target_idx].ForEachCell([&](int cell_index) {
        if (found) return;

        UnavoidableSet next_clues = current_clues;
        next_clues.AddClue(cell_index);

        // Grid weiterreichen!
        if (solve_mhs_recursive(uas,
                                cliques_size_2,
                                cliques_size_3,
                                cliques_size_4,
                                cliques_size_5,
                                next_clues,
                                count + 1,
                                original_grid)) {
            found = true;
        }
    });

    return found;
}
