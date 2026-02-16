#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17; // Max clues
static int total_found = 0;
static thread_local int branch=0;

Searcher::Searcher() {}

extern bool GetTwoDifferentSolutions(char const *puzzle, Grid &out1, Grid &out2);
extern int GetNumberOfCompletionsOfPuzzle(char const *puzzle);

char const *Searcher::grid_to_char(const Grid &g) const
{
    static thread_local char buffer[82];

    // Convert integer 0-9 to ASCII '0'-'9'
    for (int i = 0; i < 81; ++i)
    {
        buffer[i] = g[i] + '0';
    }

    //War zum testen um zu sehen ob der solver funktioniert
    //const char* valid_puzz_17="000000000000000001000002030000003020001040000005000060030000004070080009620007000";

    buffer[81] = '\0';
    //return valid_puzz_17;
    return buffer;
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
        // Sort by size then bits
        std::sort(uas.begin(), uas.end(), [](const UnavoidableSet &a, const UnavoidableSet &b) {
            int sizeA = a.size();
            int sizeB = b.size();
            if (sizeA != sizeB) return sizeA < sizeB;
            return a < b;
        });

        //Remove duplicates
        auto last = std::unique(uas.begin(), uas.end()); 
        uas.erase(last, uas.end());
    }
    else
    {
        std::cout << "Warning empty Uas list!!!!" << std::endl;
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
    buffer.reserve(200000);

    int start = 390;
    int ende = 415;

    std::cout << "Loading files " << start << " - " << ende << " into memory" << std::endl;

    for (int i = start; i <= ende; ++i)
    {
        std::string filename = "solutions_band_" + std::to_string(i) + ".bin";
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open())
            continue;

        Grid g;
        // Read the entire file into the mega_buffer
        while (readPacked(file, g))
        {
            buffer.push_back(g);
        }
        // std::cout << "Loaded file " << i << std::endl; // Optional progress log
    }

    std::cout << "Successfully loaded " << buffer.size() << " grids." << std::endl;

    std::atomic<size_t> processed_count{0};
    std::atomic<long long> total_duration_ms{0};

    long total_pruned = 0;

#pragma omp parallel for schedule(dynamic, 1) reduction(+ : total_pruned)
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

        // --- 2. Heavy Processing & Timing ---
        auto global_start_time = std::chrono::high_resolution_clock::now();

        std::vector<UnavoidableSet> uas;
        get_Unavoidables(grid, uas);

        // Perform the search
        bool found = Minimal_Hitting_Set(uas, grid);

        size_t current_count = ++processed_count;

        if (current_count <= 10 || current_count % 10000 == 0)
        {
           // 2. Calculate Elapsed Wall Time
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed_global_ms = std::chrono::duration_cast<std::chrono::milliseconds>(now - global_start_time).count();
        
        // 3. Calculate Effective Average (Wall Time / Count)
        double processing_time = (double)elapsed_global_ms / 1000.0;

#pragma omp critical(logging)
            {
               std::cout << "Processed " << current_count << "/" << buffer.size()
                      << "Time: " << processing_time << "s grid." << std::endl;
            }
        }
    }
    std::cout << "Search Complete." << std::endl;
    std::cout << "Total found: " << total_found << std::endl;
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





/*
 * FUNKTION: PrecomputeDeadMasks
 * -----------------------------
 * Zweck: Symmetriebrechung & Vermeidung von Redundanz (Permutationen).
 *
 * Das Problem:
 * Ein Hitting Set ist eine ungeordnete Menge {A, B}. 
 * Ein Suchbaum ist aber geordnet.
 * - Pfad 1: Wähle A, dann B. (Ergebnis {A, B})
 * - Pfad 2: Wähle B, dann A. (Ergebnis {A, B}) -> REDUNDANT!
 * * Die Lösung (Kanonische Ordnung):
 * Wir erzwingen eine feste Reihenfolge. Wenn wir uns entscheiden, Zelle X zu nutzen,
 * dürfen wir in diesem Ast NIEMALS mehr eine Zelle Y wählen, die "kleiner" als X ist
 * (oder die wir in einem früheren Branch für das gleiche Set übersprungen haben).
 *
 * Was diese Funktion tut:
 * Sie erstellt für jedes Unavoidable Set und jede Zelle darin eine "Dead Mask".
 * - Wenn wir Zelle C aus Set S wählen, markiert die Maske alle Zellen als "Tot",
 * die im Set S VOR der Zelle C standen.
 * - Damit verhindern wir, dass der Algorithmus "zurückgeht" und eine zuvor
 * verworfene Option später doch noch wählt.
 */
void Searcher::PrecomputeDeadMasks(const std::vector<UnavoidableSet> &uas, std::vector<std::array<UnavoidableSet, 81>> &dead_masks)
{
    dead_masks.resize(uas.size());

    for (size_t i = 0; i < uas.size(); ++i)
    {
        // For every candidate 'c' in this set...
        uas[i].ForEachCell([&](int c)
                           {
            UnavoidableSet mask;
            // ...find which neighbors 'd' are smaller than 'c'
            uas[i].ForEachCell([&](int d) {
                if (d < c) {
                    mask.AddClue(d); // Mark 'd' as dead
                }
            });
            // Save this mask for O(1) access later
            dead_masks[i][c] = mask; });
    }
}

int Searcher::Minimal_Hitting_Set(std::vector<UnavoidableSet> &uas, const Grid &original_grid)
{

 UnavoidableSet current_clues, dead_clues;
    std::vector<UnavoidableSet> cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5;

    generateCliques(uas, cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5);

    auto uas_masks = InitHittingVectors<Hitting_Vec1536>(uas);
    auto c2_masks  = InitHittingVectors<Hitting_Vec_Max>(cliques_size_2);
    auto c3_masks  = InitHittingVectors<Hitting_Vec_Max>(cliques_size_3);
    auto c4_masks  = InitHittingVectors<Hitting_Vec_Max>(cliques_size_4);
    auto c5_masks  = InitHittingVectors<Hitting_Vec_Max>(cliques_size_5);

    std::vector<std::array<UnavoidableSet, 81>> dead_masks;
    PrecomputeDeadMasks(uas, dead_masks);

    // --- Initialize State ---
    Hitting_Vec1536 uas_state; 
    Hitting_Vec_Max c2_state, c3_state, c4_state, c5_state;
    uas_state.init(uas.size());
    c2_state.init(cliques_size_2.size());
    c3_state.init(cliques_size_3.size());
    c4_state.init(cliques_size_4.size());
    c5_state.init(cliques_size_5.size());

    // --- Create Context ---
    // Note: All types are T_Base (1536) here.
    SearchContext<Hitting_Vec1536, Hitting_Vec_Max, Hitting_Vec_Max, Hitting_Vec_Max, Hitting_Vec_Max> ctx = {
        uas, dead_masks,
        uas_masks, c2_masks, c3_masks, c4_masks, c5_masks,
        cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5
    };

    // --- Start Recursion ---
    if (solve_mhs_recursive(ctx,
                            uas_state, c2_state, c3_state, c4_state, c5_state,
                            current_clues, dead_clues, 0, original_grid, false))
    {
        return 1;
    }

    return 0;
}

/*
 * FUNCTION: generateCliques
 * -------------------------
 * Precomputes sets of Disjoint Unavoidable Sets.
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

    // Start index aus dem Paper
    size_t start = 27;
    // Max Größe einer CliqueListe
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
 * Diese Funktion löst das "Minimal Hitting Set"-Problem mittels Backtracking.
 * Ziel: Finde 17 Clues, die ALLE Unavoidable Sets (UAS) schneiden.
 *
 * 1. Hitting Set Logik:
 * Ein gültiges Sudoku-Rätsel darf keine austauschbaren Lösungen haben. 
 * Jedes "Unavoidable Set" repräsentiert eine solche Austauschbarkeit. 
 * Daher muss unsere Clue-Auswahl MINDESTENS eine Zelle aus JEDEM dieser Sets enthalten.
 *
 * 2. Cliquen-basiertes Pruning:
 * Wir nutzen vorberechnete Cliquen von UAS, die disjunkt sind (keine gemeinsamen Zellen haben).
 * - Regel: Um eine Clique der Größe N zu treffen, benötigt man zwingend N Clues.
 * - Check: Wenn (verbleibende Clues < ungetroffene Cliquen-Größe), ist der branch unlösbar.
 *
 * 3. Fail-First Heuristik (Branching Strategy):
 * Bei der Auswahl des nächsten zu treffenden Sets wählen wir jenes mit der 
 * geringsten "Effective Size" (wenigste legale Kandidaten).
 * Dies erzwingt Fehler früh im Suchbaum und hält den Baum schmal.
 * Ab Tiefe >12 wird dies zur Performance-Optimierung deaktiviert.
 *
 * 4. Bit-Parallelismus:
 * Der Status (welche Sets getroffen sind) wird nicht über Listen, sondern über
 * große Bitmasken (Hitting_Vector) verwaltet. Ein einziger CPU-Befehl (bitwise OR)
 * aktualisiert den Status von tausenden Sets gleichzeitig.
 * 
 */

template <typename V_UAS, typename V_C2, typename V_C3, typename V_C4, typename V_C5>
bool Searcher::solve_mhs_recursive(const SearchContext<V_UAS,V_C2,V_C3,V_C4,V_C5> &ctx,
                                   V_UAS &uas_state,
                                   V_C2 &c2_state,
                                   V_C3 &c3_state,
                                   V_C4 &c4_state,
                                   V_C5 &c5_state,
                                   UnavoidableSet current_clues,
                                   UnavoidableSet dead_clues,
                                   int count,
                                   const Grid &original_grid,
                                   bool consolidated)
{

    // Condition wenn 18 Clues gesetzt wurden
    if (count > CLUE_LIMIT) return false;

    

    // --- CONSOLIDATION STEP (Section 7.2) ---
    // Ab tiefe 5 die datenstrukturen verkleinern da die meisten Uas schon getroffen wurden

    if (count == 5 && !consolidated)
    {
        
        // 4. Recurse with Optimized Data
        return solve_mhs_recursive(ctx,
                                   uas_state, c2_state, c3_state, c4_state, c5_state,
                                   current_clues, dead_clues, count, original_grid, true);
    }
   
    // Cliquen Check zum vorzeitigen Prunen
    /*
   Wenn k Clues gesetz wurden und es noch ein Clique 
   der Größe m existiert welche noch nicht von einem Clue getroffen wurde 
   dann benötigen wir k+m Hinweise mindestens
   */
    if (count == 13)
    {
        if (c5_state.has_unhit_sets())
        {
            //std::cout << "Puned with 5" << std::endl;
            return false;
        }
    }
    if (count == 14)
    {
        if (c4_state.has_unhit_sets())
        {
            //std::cout << "Puned with 4" << std::endl;
            return false;
        }
    }
    if (count == 15)
    {
        if (c3_state.has_unhit_sets())
        {
            //std::cout << "Puned with 3" << std::endl;
            return false;
        }
    }
    if (count == 16)
    {
        if (c2_state.has_unhit_sets())
        {
            //std::cout << "Puned with 2" << std::endl;
            return false;
        }
    }

    // --- 1. Target Selection mit Dead Clues & state Vectoren ---
    int target_idx = -1;
    int min_effective_size = 999;


    if(count>=12) {
        target_idx = uas_state.get_first_unhit_index();
    }
    else
    {
        // Iterate ONLY the sets that are currently unhit (0 bits in uas_state)
        uas_state.for_each_unhit_index([&](int i) -> bool
                                       {
                                           // Calculate effective size (Section 7.3)
                                           int eff_size = ctx.uas[i].EffectiveSize(dead_clues);

                                           // Optimization: If size is 0, this path is impossible.
                                           // Return false to stop the loop and handle failure.
                                           if (eff_size == 0)
                                           {
                                               min_effective_size = 0;
                                               return false; // Break loop
                                           }

                                           // Optimization: If size is 1, it's the best possible. Pick it immediately.
                                           if (eff_size == 1)
                                           {
                                               target_idx = i;
                                               return false; // Break loop
                                           }

                                           // Standard Min-Search
                                           if (eff_size < min_effective_size)
                                           {
                                               min_effective_size = eff_size;
                                               target_idx = i;
                                           }

                                           return true; // Continue loop
                                       });

        // If we found a 0-size set, this branch is dead.
        if (min_effective_size == 0)
            return false;
    }

      
    // if(target_idx==-1) std::cout<<"depth: "<<count<<std::endl;

    // --- BASISFALL & VERIFIKATION ---
    // Wenn target_idx == -1 && count==17, haben wir alle bekannten Sets getroffen mit 17 Hinweisen
    if (target_idx == -1)
    {   

        // Wenn wir alle Sets getrtoffen Haben mit 17 Clues, lösung an den solver weitergeben
        if (count == CLUE_LIMIT)
        {
            Grid verify_grid;
            std::fill(std::begin(verify_grid), std::end(verify_grid), 0);

            current_clues.ForEachCell([&](int idx)
                                      { verify_grid[idx] = original_grid[idx]; });

            int solutions = GetNumberOfCompletionsOfPuzzle(grid_to_char(verify_grid));
            //std::cout<<"num of solutions" << solutions<<std::endl;

            // Eindeutigkeit Checken
            if (solutions == 1)
            {
                // Es Gibt nur eine Lösung das Grid dann rausgeben
                 #pragma omp critical
                {
                    total_found++;
                    std::cout << "FOUND 17-CLUE SUDOKU! Found " << total_found << "/49158" << std::endl;
                    for (int i = 0; i < 81; ++i)
                        std::cout << (int)verify_grid[i];
                    std::cout << std::endl;
                }
                return true;
            }
            else if (solutions == 2)
            {

                /*
                Grid sol1, sol2;
                GetTwoDifferentSolutions(grid_to_char(verify_grid), sol1, sol2);

                UnavoidableSet diff1;
                UnavoidableSet diff2;

                for (int i = 0; i < 81; i++)
                {
                    if (sol1[i] != original_grid[i]) diff1.AddClue(i);

                    if(sol2[i]!=original_grid[i])diff2.AddClue(i);
                }

                int thread_id = omp_get_thread_num();

                 #pragma omp critical
                {
                    std::cout << "Thread: " << thread_id << "\t";
                    std::cout << "Set to add for sol1: " << diff1.size() << std::endl;
                    std::cout << "Set to add for sol2: " << diff2.size() << std::endl;
                    std::cout<<"Original Grid: "<<std::endl;
                    
                    for (int i = 0; i < 81; ++i) std::cout << (int)original_grid[i];
                    std::cout << std::endl;
                    
                    std::cout << "Solution Grids:" << std::endl;

                    for (int i = 0; i < 81; ++i)
                        std::cout << (int)sol1[i];
                    std::cout << std::endl;

                    for (int i = 0; i < 81; ++i)
                        std::cout << (int)sol2[i];
                    std::cout << std::endl;

                    std::cout << "--------------------" << std::endl;
                }
                */
                return false;
            }
        }
        else
        {
            // Sonderfall falls alle Sets getroffen wurden aber weniger als 17 Hinweise gesetzt wurden dann suche nach einem Hinweis
            bool found = false;

            for (int cell = 0; cell < 81; cell++)
            {
                if (found)
                    break; // Early exit if found

                // If cell is already used or marked dead, skip
                if (current_clues.HasClue(cell) || dead_clues.HasClue(cell))
                    continue;

                // Prepare next recursion
                UnavoidableSet next_clues = current_clues;
                next_clues.AddClue(cell);
                //std::cout<<"Cell added to Clues"<<cell<<std::endl;

                // Update dead clues
                UnavoidableSet next_dead_clues = dead_clues;
                next_dead_clues.AddClue(cell);

                if (solve_mhs_recursive(ctx,
                                        uas_state, c2_state, c3_state, c4_state, c5_state,
                                        next_clues, next_dead_clues, count + 1, original_grid, consolidated))
                {
                    found = true;
                }
            }
            return found;
        }
    }

    // --- 3. Branching mit Dead Clues ---
    bool found = false;
    ctx.uas[target_idx].ForEachCell([&](int cell_index)
                                    {                              
        if (found) return;

        // --- LOGIK: DEAD CLUES (Symmetriebrechung) ---
        /*
         * Check: "Habe ich diese Zelle schon ausgeschlossen?"
         *
         * dead_clues enthält zwei Arten von verbotenen Zellen:
         * 1. Bereits gewählte Clues (wir können eine Zelle nicht 2x wählen).
         * 2. "Lexikographisch kleinere" Zellen aus früheren Entscheidungen.
         *
         * Beispiel:
         * Ziel-Set hat Zellen {10, 20, 30}.
         * - Branch 1 wählt 10. Alles ok.
         * - Branch 2 wählt 20. Hier MUSS Zelle 10 "tot" sein.
         * Warum? Hätten wir 10 gewollt, hätten wir sie in Branch 1 gewählt.
         * Würden wir jetzt 20 wählen und später zufällig die 10 (für ein anderes Set),
         * hätten wir das Set {10, 20}. Aber das Set {10, 20} wurde bereits
         * in Branch 1 (Start mit 10 -> später 20) gefunden.
         *
         */
        if (dead_clues.HasClue(cell_index)) {
            return;
        }

        static thread_local long long sum_construct = 0;
        static thread_local long long sum_calc = 0;
        static thread_local long long sum_rest = 0;
        static thread_local long long sum_total = 0;

        branch++;
        auto t0 = std::chrono::high_resolution_clock::now();

        // --- PHASE 1: KONSTRUKTION (Allocation / Default Constructor) ---
        // Wir deklarieren hier nur. Wenn der Default-Konstruktor teuer ist (z.B. Nullen des Arrays), sehen wir das hier.
        V_UAS next_uas_state;
        V_C2  next_c2_state;
        V_C3  next_c3_state;
        V_C4  next_c4_state;
        V_C5  next_c5_state;

        // 2. Checkpoint: Nach Konstruktion
        auto t1 = std::chrono::high_resolution_clock::now();

        // --- PHASE 2: OPERATION (Clone & Or) ---
        // Hier passiert die eigentliche Logik
        next_uas_state.clone_and_or(uas_state, ctx.uas_masks[cell_index]);
        next_c2_state.clone_and_or(c2_state, ctx.c2_masks[cell_index]);
        next_c3_state.clone_and_or(c3_state, ctx.c3_masks[cell_index]);
        next_c4_state.clone_and_or(c4_state, ctx.c4_masks[cell_index]);
        next_c5_state.clone_and_or(c5_state, ctx.c5_masks[cell_index]);

        // 3. Checkpoint: Nach Rechenoperation
        auto t2 = std::chrono::high_resolution_clock::now();

        // --- PHASE 3: REST (Clues & Dead) ---
        UnavoidableSet next_clues = current_clues;
        next_clues.AddClue(cell_index);
        UnavoidableSet next_dead_clues = dead_clues.Union(ctx.dead_masks[target_idx][cell_index]);

        // 4. Ende
        auto t3 = std::chrono::high_resolution_clock::now();

        // --- ZEITEN AUFSUMMIEREN ---
        // Wir casten direkt zu int64 (nanoseconds), um Overhead gering zu halten
        sum_construct += (t1 - t0).count(); // raw ticks (meist ns)
        sum_calc += (t2 - t1).count();
        sum_rest += (t3 - t2).count();
        sum_total += (t3 - t0).count();

        // Logging (alle 100.000 Branches)
        if (branch % 100000 == 0)
        {
             // Durchschnitt berechnen: Summe / Anzahl
        double avg_construct = (double)sum_construct / 100000.0;
        double avg_calc      = (double)sum_calc      / 100000.0;
        double avg_rest      = (double)sum_rest      / 100000.0;
        double avg_total     = (double)sum_total     / 100000.0;

        #pragma omp critical(logging)
        {
            std::cout << "T" << omp_get_thread_num() 
                      << " | Avg Total: " << avg_total << " ns"
                      << " | Avg Const: " << avg_construct << " ns"
                      << " | Avg Calc: "  << avg_calc << " ns"
                      << " | Avg Rest: "  << avg_rest << " ns"
                      << std::endl;
        }

        // Reset für die nächsten 100k
        sum_construct = 0;
        sum_calc = 0;
        sum_rest = 0;
        sum_total = 0;

        }

        // --- RECURSE ---
        if (solve_mhs_recursive(ctx, 
                                next_uas_state, next_c2_state, next_c3_state, next_c4_state, next_c5_state,
                                next_clues, next_dead_clues, count + 1, original_grid, consolidated)) 
        {
            found = true;
        } });

    return found;
}

 template <typename V_UAS, typename V_C2, typename V_C3, typename V_C4, typename V_C5>
    bool consolidate_and_solve(const SearchContext<V_UAS,V_C2,V_C3,V_C4,V_C5> &old_ctx,
                                     UnavoidableSet current_clues,
                                     UnavoidableSet dead_clues,
                                     int count,
                                     const Grid &original_grid)
{
  // --- 1. Filter Data (With Truncation for Cliques) ---
    std::vector<UnavoidableSet> next_uas, next_c2, next_c3, next_c4, next_c5;
    std::vector<std::array<UnavoidableSet, 81>> next_dead_masks;

    // A. Filter UAS (Keep ALL unhit sets, no truncation)
    for (size_t i = 0; i < old_ctx.uas.size(); ++i) {
        if (old_ctx.uas[i].isDisjointFrom(current_clues)) {
            next_uas.push_back(old_ctx.uas[i]);
            next_dead_masks.push_back(old_ctx.dead_masks[i]);
        }
    }

    // B. Filter Cliques (Truncate if they exceed fixed vector capacity)
    
    // C2 -> Cap at 384
    for (const auto &c : old_ctx.cliques_2) {
        if (c.isDisjointFrom(current_clues)) {
            if (next_c2.size() >= 384) break; // Discard excess
            next_c2.push_back(c);
        }
    }

    // C3 -> Cap at 1280
    for (const auto &c : old_ctx.cliques_3) {
        if (c.isDisjointFrom(current_clues)) {
            if (next_c3.size() >= 1280) break; // Discard excess
            next_c3.push_back(c);
        }
    }

    // C4 -> Cap at 1536
    for (const auto &c : old_ctx.cliques_4) {
        if (c.isDisjointFrom(current_clues)) {
            if (next_c4.size() >= 1536) break; // Discard excess
            next_c4.push_back(c);
        }
    }

    // C5 -> Cap at 1536
    for (const auto &c : old_ctx.cliques_5) {
        if (c.isDisjointFrom(current_clues)) {
            if (next_c5.size() >= 1536) break; // Discard excess
            next_c5.push_back(c);
        }
    }

    // --- 2. Initialize Fixed Clique Masks ---
    auto next_c2_masks = Searcher::InitHittingVectors<Hitting_Vec384>(next_c2);
    auto next_c3_masks = Searcher::InitHittingVectors<Hitting_Vec1280>(next_c3);
    auto next_c4_masks = Searcher::InitHittingVectors<Hitting_Vec1536>(next_c4);
    auto next_c5_masks = Searcher::InitHittingVectors<Hitting_Vec1536>(next_c5);

    Hitting_Vec384  state_c2; state_c2.init(next_c2.size());
    Hitting_Vec1280 state_c3; state_c3.init(next_c3.size());
    Hitting_Vec1536 state_c4; state_c4.init(next_c4.size());
    Hitting_Vec1536 state_c5; state_c5.init(next_c5.size());

    // --- 3. Dynamic Dispatch based on UAS Size ---
    size_t uas_count = next_uas.size();

    // Helper Lambda to avoid code duplication inside the if/else blocks
    // This creates the context and calls the solver for a specific UAS vector type
    auto run_solver = [&](auto dummy_uas_type) -> bool {
        using T_UAS = decltype(dummy_uas_type);
        
        // Init UAS Masks & State with the CHOSEN size
        auto next_uas_masks = InitHittingVectors<T_UAS>(next_uas);
        T_UAS state_uas; 
        state_uas.init(next_uas.size());

        // Construct the Mixed-Type Context
        SearchContext<T_UAS, Hitting_Vec384, Hitting_Vec1280, Hitting_Vec1536, Hitting_Vec1536> next_ctx = {
            next_uas, next_dead_masks,
            next_uas_masks, next_c2_masks, next_c3_masks, next_c4_masks, next_c5_masks,
            next_c2, next_c3, next_c4, next_c5
        };

        return solve_mhs_recursive(next_ctx, 
                                   state_uas, state_c2, state_c3, state_c4, state_c5,
                                   current_clues, dead_clues, count, original_grid, true);
    };

    // --- Select the Smallest Container for UAS ---
    if (uas_count <= 128) {
        return run_solver(Hitting_Vec128{});
    } 
    else if (uas_count <= 384) {
        return run_solver(Hitting_Vec384{});
    } 
    else if (uas_count <= 1280) {
        return run_solver(Hitting_Vec1280{});
    } 
    else {
        // Fallback to 1536 if still very large
        return run_solver(Hitting_Vec1536{});
    }
}


