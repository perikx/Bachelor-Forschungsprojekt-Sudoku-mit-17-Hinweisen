#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17; // Max clues
static int total_found=0;

Searcher::Searcher() {}

// Rückgabe: 0 = keine Lösung, 1 = genau eine, 2 = mehr als eine
int solve_count(int *grid, int count_limit = 2)
{
    int row = -1, col = -1;
    bool isEmpty = false;
    for (int i = 0; i < 81; i++)
    {
        if (grid[i] == 0)
        {
            row = i / 9;
            col = i % 9;
            isEmpty = true;
            break;
        }
    }
    if (!isEmpty)
        return 1; // Eine Lösung gefunden

    int count = 0;
    for (int num = 1; num <= 9; num++)
    {
        // Schnell-Check: Darf num hier hin? (Zeile, Spalte, Box)
        bool safe = true;
        for (int k = 0; k < 9; k++)
        {
            if (grid[row * 9 + k] == num || grid[k * 9 + col] == num)
            {
                safe = false;
                break;
            }
        }
        if (safe)
        {
            int boxRow = row - row % 3;
            int boxCol = col - col % 3;
            for (int r = 0; r < 3; r++)
            {
                for (int c = 0; c < 3; c++)
                {
                    if (grid[(boxRow + r) * 9 + (boxCol + c)] == num)
                    {
                        safe = false;
                        break;
                    }
                }
                if (!safe)
                    break;
            }
        }

        if (safe)
        {
            grid[row * 9 + col] = num;
            count += solve_count(grid, count_limit - count);
            grid[row * 9 + col] = 0; // Backtrack
            if (count >= count_limit)
                return count; // Early exit
        }
    }
    return count;
}

void Searcher::init()
{
    band_gen.init(raw_to_id_map, canonical_clues);
    // for (int i = 0; i < canonical_clues.size(); i++)std::cout << "Band " << i << "minClues" << canonical_clues[i] << std::endl;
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


// --- SEARCH ---
void Searcher::search()
{
    std::cout << "Starting Full Search..." << std::endl;
    
   std::cout << "Hardware Concurrency: " << omp_get_max_threads() << " Threads" << std::endl;
   std::vector<Grid> buffer;
    // Optional: Reserve memory to avoid reallocations. 
    // Assuming roughly 2 million grids; adjust if you have significantly more RAM/Grids.
    buffer.reserve(200000);
    
    int start=400;
    int ende=415;

    std::cout << "Loading files " <<start<<" - "<<ende<< " into memory" << std::endl;
    
    for (int i = start; i <= ende; ++i)
    {
        std::string filename = "solutions_band_" + std::to_string(i) + ".bin";
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) 
            continue;

        Grid g;
        // Read the entire file into the mega_buffer
        while (readPacked(file, g)) {
            buffer.push_back(g);
        }
        // std::cout << "Loaded file " << i << std::endl; // Optional progress log
    }
    
    std::cout << "Successfully loaded " << buffer.size() << " grids." << std::endl;
    std::cout << "Starting parallel processing..." << std::endl;

    long total_pruned = 0;

#pragma omp parallel for schedule(dynamic, 1) reduction(+ : total_pruned )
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
                    total_pruned++;
                    continue;
                }

                auto start_Grid= std::chrono::high_resolution_clock::now();

                std::vector<UnavoidableSet> uas;
                get_Unavoidables(grid, uas);

                if (!Minimal_Hitting_Set(uas, grid))
                {
                  auto end_Grid = std::chrono::high_resolution_clock::now();
                  std::chrono::duration<double> diff = end_Grid - start_Grid;
                  std::cout<< "Time to reject a Grid "<<diff.count()<<std::endl; 

                    total_pruned++;
                    continue;  
                }
                auto end_Grid = std::chrono::high_resolution_clock::now();
                std::chrono::duration<double> diff = end_Grid - start_Grid;
                std::cout<< "Found a 17 Sudoku Time " <<diff.count()<<std::endl;

                 #pragma omp critical
                {
                    std::cout << "Candidate found at index " << k << std::endl;
                }
            }

            std::cout << "Search Complete." << std::endl;
            std::cout << "Total pruned: " << total_pruned << std::endl;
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

int Searcher::Minimal_Hitting_Set(std::vector<UnavoidableSet> &uas, const Grid &original_grid)
{
    UnavoidableSet current_clues,dead_clues;
    std::vector<UnavoidableSet> cliques_size_2;
    std::vector<UnavoidableSet> cliques_size_3;
    std::vector<UnavoidableSet> cliques_size_4;
    std::vector<UnavoidableSet> cliques_size_5;

    generateCliques(uas, cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5);
    
    if (solve_mhs_recursive(uas, current_clues,dead_clues,0, original_grid, cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5))
    {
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
    // std::cout << "Uas.size(): " << uas.size() << std::endl;

    cliques_size_2.clear();
    cliques_size_3.clear();
    cliques_size_4.clear();
    cliques_size_5.clear();

    // 1. Pre-compute Adjacency List
    // adjacency[i] contains all 'uas[j]' (where j > i) that are disjoint from uas[i].
    
    std::vector<std::vector<size_t>> adjacency(uas.size());
    
    for (size_t i = 0; i < uas.size(); ++i)
    {
        for (size_t j = i + 1; j < uas.size(); ++j)
        {
            if (uas[i].isDisjointFrom(uas[j]))
            {
                adjacency[i].push_back(j);
            }
        }
    }

    //Start index aus dem Paper
    size_t start = 27;
    const size_t MAX_CLIQUES = 32768;

    for (size_t i = start; i < uas.size(); ++i)
    {
        // Early exit if all vectors are full
        if (cliques_size_2.size() >= MAX_CLIQUES && cliques_size_3.size() >= MAX_CLIQUES &&
            cliques_size_4.size() >= MAX_CLIQUES && cliques_size_5.size() >= MAX_CLIQUES)
        {
            break;
        }

        // Iterate over pre-calculated disjoint candidates for 'i'
        for (size_t j : adjacency[i])
        {
            UnavoidableSet c2 = uas[i].Union(uas[j]);

            if (cliques_size_2.size() < MAX_CLIQUES)
            {
                cliques_size_2.push_back(c2);
            }

            for (size_t k : adjacency[j])
            {
                // Verify k is also disjoint from i (candidate must be a mutual neighbor)
                if (c2.isDisjointFrom(uas[k])) 
                {
                    UnavoidableSet c3 = c2.Union(uas[k]);

                    if (cliques_size_3.size() < MAX_CLIQUES)
                    {
                        cliques_size_3.push_back(c3);
                    }

                    for (size_t l : adjacency[k])
                    {
                        if (c3.isDisjointFrom(uas[l]))
                        {
                            UnavoidableSet c4 = c3.Union(uas[l]);

                            if (cliques_size_4.size() < MAX_CLIQUES)
                            {
                                cliques_size_4.push_back(c4);
                            }

                            for (size_t m : adjacency[l])
                            {
                                if (c4.isDisjointFrom(uas[m]))
                                {
                                    UnavoidableSet c5 = c4.Union(uas[m]);

                                    if (cliques_size_5.size() < MAX_CLIQUES)
                                    {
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
bool Searcher::solve_mhs_recursive(const std::vector<UnavoidableSet> &uas,
                                   UnavoidableSet current_clues,
                                   UnavoidableSet dead_clues,
                                   int count,
                                   const Grid &original_grid,
                                   std::vector<UnavoidableSet> &cliques_size_2,
                                   std::vector<UnavoidableSet> &cliques_size_3,
                                   std::vector<UnavoidableSet> &cliques_size_4,
                                   std::vector<UnavoidableSet> &cliques_size_5)
{

    // Cliquen Check zum vorzeitigen Prunen
    /*
    Wenn k Clues gesetz wurden und es noch ein Clique der Größe m sodass
    k+m=18 dann benötigt wir mehr als 17 Hinweise
    */

    //Condition wenn 18 Clues gesetzt wurden
    if (count > 17) {
        return false; 
    }

    if (current_clues.size() == 13)
    {
        for (auto cl5 : cliques_size_5)
        {
            if (cl5.isDisjointFrom(current_clues))
            {
                return false;
            }
        }
    }
    if (current_clues.size() == 14)
    {
        for (auto cl4 : cliques_size_4)
        {
            if (cl4.isDisjointFrom(current_clues))
            {
                return false;
            }
        }
    }
    if (current_clues.size() == 15)
    {
        for (auto cl3 : cliques_size_3)
        {
            if (cl3.isDisjointFrom(current_clues))
            {
                return false;
            }
        }
    }
    if (current_clues.size() == 16)
    {
        for (auto cl2 : cliques_size_2)
        {
            if (cl2.isDisjointFrom(current_clues))
            {
                return false;
            }
        }
    }

    // --- 1. Target Selection mit Dead Clues ---
    int target_idx = -1;
    int min_effective_size = 999;
    for (size_t i = 0; i < uas.size(); ++i)
    {
        if (uas[i].isDisjointFrom(current_clues))
        {

            // Dead Clue Vector target selection
            if (count < 12)
            {
                int eff_size=uas[i].EffectiveSize(dead_clues);
                if (eff_size == 0)
                {
                    return false;
                }

                if (eff_size==1)
                {
                    target_idx = i;
                    break;
                }

                if (eff_size < min_effective_size) {
                    min_effective_size = eff_size;
                    target_idx = i;
                }
            }
            else{

                if (uas[i].EffectiveSize(dead_clues) == 0)
                {
                    return false;
                }

                target_idx = i;
                break;
            }
        }
    }

    // --- BASISFALL & VERIFIKATION ---
    // Wenn target_idx == -1, haben wir alle bekannten Sets getroffen.
    // JETZT müssen wir prüfen, ob das Sudoku wirklich eindeutig ist.
    if (target_idx == -1)
    {
        int verify_grid[81];
        // Alle anderen Zellen auf 0 setzen (die ForEachCell oben erwischt nur die Clues)
        // Besserer Weg: Erst alles 0, dann füllen.
        std::fill(std::begin(verify_grid), std::end(verify_grid), 0);

        current_clues.ForEachCell([&](int idx)
                                  {
            // Hier passiert die Magie: Wir holen den echten Wert (1-9) aus dem original_grid
            verify_grid[idx] = original_grid[idx]; });

        // Der entscheidende Check:
        
        if (solve_count(verify_grid) == 1)
        {
            #pragma omp critical
            {
                total_found++;
                std::cout << "FOUND 17-CLUE SUDOKU!" <<"Found "<<total_found<<"/49158"<< std::endl;
                // Ausgabe des Grids zur späteren Analyse
                for (int k = 0; k < 81; k++)
                    std::cout << verify_grid[k] << "";
                std::cout << std::endl;
            }
            return true; // ECHTER Erfolg
        }

        return false; // Falscher Alarm (Hitting Set passt, aber Sudoku hat 2 Lösungen)
    }
    
    /*
    //Vorest auskommentiert weil schon die vorberechneten Cliquen zum prunen benutzt werden
        // --- 2. Pruning ---
        int needed = 0;
        UnavoidableSet conflict_mask;
        for (size_t i = target_idx; i < uas.size(); ++i)
        {
            if (uas[i].isDisjointFrom(current_clues))
            {
                if (uas[i].isDisjointFrom(conflict_mask))
                {
                    needed++;
                    conflict_mask = conflict_mask.Union(uas[i]);
                }
            }
        }

        if (count + needed > CLUE_LIMIT){
             return false;
        }
    */
   
    // --- 3. Branching mit Dead Clues ---
    bool found = false;
    uas[target_idx].ForEachCell([&](int cell_index)
    {
        if (found) return;

        // DEAD CLUE CHECK:
        if (dead_clues.HasClue(cell_index)) {
            return;
        }

        UnavoidableSet next_clues = current_clues;
        next_clues.AddClue(cell_index);

        UnavoidableSet next_dead_clues = dead_clues;
        
        // This forces the "Canonical Ordering" (we only find {A, B}, never {B, A}).
        uas[target_idx].ForEachCell([&](int sibling) {
             if (sibling < cell_index) { 
                 next_dead_clues.AddClue(sibling);
             }
        });

        // Recurse
        if (solve_mhs_recursive(uas, next_clues, next_dead_clues,count + 1, original_grid, 
                                cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5)) 
        {
            found = true;
        } 
    });

    return found;
}