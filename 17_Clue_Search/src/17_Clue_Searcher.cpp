#include "17_Clue_Searcher.hpp"
#include <omp.h>

const int BAND_OFFSETS[3] = {0, 27, 54};
const int BUFFER_SIZE = 50000;
const int CLUE_LIMIT = 17; // Max clues
static int total_found = 0;
static thread_local int hit_found=0;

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
    buffer.reserve(200000);

    int start = -1;
    int ende = -1;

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

        /*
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
        */

    auto total_start_time = std::chrono::high_resolution_clock::now();

    auto grid_start_time = std::chrono::high_resolution_clock::now();

    std::vector<UnavoidableSet> uas;
    get_Unavoidables(grid, uas);

   

    // Perform the search

    bool found = Minimal_Hitting_Set(uas, grid);

    auto grid_end_time = std::chrono::high_resolution_clock::now();

    size_t current_count = ++processed_count;

   
    if (current_count <= 10 || current_count % 100 == 0)
    {
        
        std::chrono::duration<double> grid_duration = grid_end_time - grid_start_time;
        double grid_seconds = grid_duration.count();

        auto now = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> total_duration = now - total_start_time;
        double total_seconds = total_duration.count();
        
        double grids_per_sec = (total_seconds > 0) ? (current_count / total_seconds) : 0.0;

        #pragma omp critical(logging)
        {

            int count4 = 0;
            int count6 = 0;
            int count7 = 0;
            int count8 = 0;
            int count9 = 0;
            int count10 = 0;
            int count11 = 0;
            int count12 = 0;

            for (auto ua : uas)
            {

                if (ua.size() == 4)
                    count4++;
                if (ua.size() == 6)
                    count6++;
                if (ua.size() == 7)
                    count7++;
                if (ua.size() == 8)
                    count8++;
                if (ua.size() == 9)
                    count9++;
                if (ua.size() == 10)
                    count10++;
                if (ua.size() == 11)
                    count11++;
                if (ua.size() == 12)
                    count12++;
            }

            std::cout << "UAS total:" << uas.size()
                      << " 4:" << count4
                      << " 6:" << count6
                      << " 7:" << count7
                      << " 8:" << count8
                      << " 9:" << count9
                      << " 10:" << count10
                      << " 11:" << count11
                      << " 12:" << count12 << std::endl;

            std::cout << "[Progress] " << current_count << "/" << buffer.size()
                      << " | Grid Time: " << std::fixed << grid_seconds << "s" 
                      << " | Avg Speed: " << grids_per_sec << " grids/s"       
                      << std::endl;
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
 * FUNKTION: InitHittingVectors
 * ----------------------------
 * Prinzip: Vorberechneter "Invertierter Index" (Lookup Table)
 *
 * Das Problem:
 * Die Rohdaten sagen uns: "Unavoidable Set 5 besteht aus den Zellen {A, B, C}".
 * Im Solver wählen wir aber eine Zelle (z.B. A) und wollen sofort wissen: 
 * "Welche Sets habe ich damit zerstört?"
 *
 * Die Lösung (Transponierung):
 * Wir drehen die Datenstruktur um. Wir erstellen für jede der 81 Zellen eine Bitmaske.
 * - Maske[Zelle_A] hat an Position 5 eine '1'.
 *
 * Der Performance-Gewinn:
 * Statt im Solver über tausende Sets zu iterieren ("Ist Zelle A in Set 1? In Set 2? ..."),
 * machen wir nur eine einzige, extrem schnelle Operation:
 * Current_State = Current_State | Maske[Zelle_A];
 *
 * Das macht das Update des Suchzustands von O(N) zu O(1) (konstante Zeit).
 */
std::vector<Hitting_Vector> Searcher::InitHittingVectors(const std::vector<UnavoidableSet> &U)
{
    std::vector<Hitting_Vector> hitvec(81);
    int m = U.size();

    // 1. "create array hitvec[0..80]"
    // Initialize all 81 vectors to hold 'm' bits (initially all 0)
    for (int c = 0; c < 81; ++c)
    {
        hitvec[c].init(m);
    }

    for (int i = 0; i < m; ++i)
    {
        // Iterate over the cells (clues) in the i-th set
        U[i].ForEachCell([&](int c)
                         {
            // Set the i-th bit for clue 'c'
            hitvec[c].set_bit(i); });
    }

    return hitvec;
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

    std::vector<Hitting_Vector_1280> uas_masks;
    GenerateHitVec(uas,uas_masks);

    std::vector<Hitting_Vector> c2_masks;
    std::vector<Hitting_Vector> c3_masks;
    std::vector<Hitting_Vector> c4_masks;
    std::vector<Hitting_Vector> c5_masks;

    GenerateHitVec(cliques_size_2,c2_masks);
    GenerateHitVec(cliques_size_3,c3_masks);
    GenerateHitVec(cliques_size_4,c4_masks);
    GenerateHitVec(cliques_size_5,c5_masks);
    

    std::vector<Hitting_Vector_10240> consolidated_c2_masks;
    std::vector<Hitting_Vector_8192> consolidated_c3_masks;
    std::vector<Hitting_Vector_5120> consolidated_c4_masks;
    std::vector<Hitting_Vector_2560> consolidated_c5_masks;

    std::vector<std::array<UnavoidableSet, 81>> dead_masks;
    PrecomputeDeadMasks(uas, dead_masks);

    Hitting_Vector_1280  uas_state;
    Hitting_Vector c2_state;
    Hitting_Vector c3_state;
    Hitting_Vector c4_state;
    Hitting_Vector c5_state;

    Hitting_Vector_10240 consolidated_c2_state;
    Hitting_Vector_8192 consolidated_c3_state;
    Hitting_Vector_5120 consolidated_c4_state;
    Hitting_Vector_2560 consolidated_c5_state;


    uas_state.init(uas.size());
    c2_state.init(cliques_size_2.size());
    c3_state.init(cliques_size_3.size());
    c4_state.init(cliques_size_4.size());
    c5_state.init(cliques_size_5.size());

    SearchContext ctx = {
        uas, dead_masks,uas_masks,
        consolidated_c2_masks,consolidated_c3_masks,consolidated_c4_masks,consolidated_c5_masks,
        c2_masks, c3_masks, c4_masks, c5_masks,
        cliques_size_2, cliques_size_3, cliques_size_4, cliques_size_5};

    
    if (solve_mhs_recursive(ctx,
                            uas_state, c2_state, c3_state, c4_state, c5_state
                            ,consolidated_c2_state,consolidated_c3_state,
                            consolidated_c4_state,consolidated_c5_state,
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

bool Searcher::solve_mhs_recursive(const SearchContext &ctx,
                                   Hitting_Vector_1280 &uas_state,
                                   Hitting_Vector &c2_state,
                                   Hitting_Vector &c3_state,
                                   Hitting_Vector &c4_state,
                                   Hitting_Vector &c5_state,
                                   Hitting_Vector_10240 &consolidated_c2_state,
                                   Hitting_Vector_8192 &consolidated_c3_state,
                                   Hitting_Vector_5120 &consolidated_c4_state,
                                   Hitting_Vector_2560 &consolidated_c5_state,
                                   UnavoidableSet current_clues,
                                   UnavoidableSet dead_clues,
                                   int count,
                                   const Grid &original_grid,
                                   bool consolidated)
{

    // Condition wenn 18 Clues gesetzt wurden
    if (count > CLUE_LIMIT)
        return false;

    // --- CONSOLIDATION STEP (Section 7.2) ---
    // Ab tiefe 5 die datenstrukturen verkleinern da die meisten Uas schon getroffen wurden

    if (count == 5 && !consolidated)
    {
        std::vector<UnavoidableSet> next_uas, next_c2, next_c3, next_c4, next_c5;
        std::vector<std::array<UnavoidableSet, 81>> next_dead_masks;

        next_uas.reserve(1280);
        next_dead_masks.reserve(ctx.uas.size());

        // ... (UAS Loop unverändert) ...
        for (size_t i = 0; i < ctx.uas.size(); ++i) {
             if (ctx.uas[i].isDisjointFrom(current_clues)) {
                 next_uas.push_back(ctx.uas[i]);
                 next_dead_masks.push_back(ctx.dead_masks[i]);
             }
        }

        // --- Reservierungen angepasst ---
        next_c2.reserve(10240); 
        next_c3.reserve(8192);
        next_c4.reserve(5120);
        next_c5.reserve(2560);

        // --- Cliques 2 (Limit 10240) ---
        for (const auto &c : ctx.cliques_2)
        {
            if (next_c2.size() == 10240) break; // Limit erhöht
            if (c.isDisjointFrom(current_clues)) {
                next_c2.push_back(c);
            }
        }

        // --- Cliques 3 (Limit 8192) ---
        for (const auto &c : ctx.cliques_3) {
            if (next_c3.size() == 8192) break; // Limit erhöht
            if (c.isDisjointFrom(current_clues)) {
                next_c3.push_back(c);
            }
        }

        // --- Cliques 4 (Limit 5120) ---
        for (const auto &c : ctx.cliques_4) {
            if (next_c4.size() == 5120) break; // Limit erhöht
            if (c.isDisjointFrom(current_clues)) {
                next_c4.push_back(c);
            }
        }

        // --- Cliques 5 (Limit 2560) ---
        for (const auto &c : ctx.cliques_5) {
            if (next_c5.size() == 2560) break; // Limit erhöht
            if (c.isDisjointFrom(current_clues)) {
                next_c5.push_back(c);
            }
        }

        std::vector<Hitting_Vector_1280> next_uas_masks;
        GenerateHitVec(next_uas, next_uas_masks);
        std::vector<Hitting_Vector_10240> consolidated_c2_masks;
        GenerateHitVec(next_c2, consolidated_c2_masks);
        std::vector<Hitting_Vector_8192> consolidated_c3_masks;
        GenerateHitVec(next_c3, consolidated_c3_masks);
        std::vector<Hitting_Vector_5120> consolidated_c4_masks;
        GenerateHitVec(next_c4, consolidated_c4_masks);
        std::vector<Hitting_Vector_2560> consolidated_c5_masks;
        GenerateHitVec(next_c5, consolidated_c5_masks);

        // --- Typen der States angepasst ---
        Hitting_Vector_1280 next_uas_state;
        Hitting_Vector_10240 next_c2_state_new;
        Hitting_Vector_8192  next_c3_state_new;
        Hitting_Vector_5120  next_c4_state_new;
        Hitting_Vector_2560  next_c5_state_new;

        next_uas_state.init(next_uas.size());
        next_c2_state_new.init(next_c2.size());
        next_c3_state_new.init(next_c3.size());
        next_c4_state_new.init(next_c4.size());
        next_c5_state_new.init(next_c5.size());

        current_clues.ForEachCell([&](int idx) {        
             next_c2_state_new.bitwise_OR(next_c2_state_new, consolidated_c2_masks[idx]);
             next_c3_state_new.bitwise_OR(next_c3_state_new, consolidated_c3_masks[idx]);
             next_c4_state_new.bitwise_OR(next_c4_state_new, consolidated_c4_masks[idx]);
             next_c5_state_new.bitwise_OR(next_c5_state_new, consolidated_c5_masks[idx]);
        });

        SearchContext next_ctx = {
            next_uas, next_dead_masks,
            next_uas_masks, 
            consolidated_c2_masks, consolidated_c3_masks, consolidated_c4_masks, consolidated_c5_masks, 
            ctx.c2_masks,ctx.c3_masks,ctx.c4_masks,ctx.c5_masks,
            next_c2, next_c3, next_c4, next_c5
        };

        // 4. Recurse with Optimized Data
        return solve_mhs_recursive(next_ctx,
                                   next_uas_state,
                                   c2_state,
                                   c3_state, c4_state, c5_state,
                                   next_c2_state_new,
                                   next_c3_state_new,
                                   next_c4_state_new,
                                   next_c5_state_new,
                                   current_clues, dead_clues, count, original_grid, true);
    }
    // Cliquen Check zum vorzeitigen Prunen
    /*
   Wenn k Clues gesetz wurden und es noch ein Clique 
   der Größe m existiert welche noch nicht von einem Clue getroffen wurde 
   dann benötigen wir k+m Hinweise mindestens
   */
   //Update the Cliques Hitting_Vectors
    // --- BENCHMARKING & PRUNING (Lazy Update mit Bugfix) ---

    // --- C5 PRUNING (Tiefe 13) ---
    if (count == 13)
    {
        if (consolidated_c5_state.has_unhit_sets()) return false;
    }

    // --- C4 PRUNING (Tiefe 14) ---
    if (count == 14)
    {
        if (consolidated_c4_state.has_unhit_sets()) return false;
    }

    // --- C3 PRUNING (Tiefe 15) ---
    if (count == 15)
    {

        if (consolidated_c3_state.has_unhit_sets()) return false;
    }

    // --- C2 PRUNING (Tiefe 16) ---
    if (count == 16)
    {
        if (consolidated_c2_state.has_unhit_sets()) return false;
    }

    // --- 1. Target Selection mit Dead Clues & state Vectoren ---
    int target_idx = -1;
    int min_effective_size = 999;

    if (count >= 12)
    {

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

    // --- BASISFALL & VERIFIKATION ---
    // Wenn target_idx == -1 && count==17, haben wir alle bekannten Sets getroffen mit 17 Hinweisen
    if (target_idx == -1)
    {    
        /*
        hit_found++;  
        if(hit_found%10==0){
            #pragma omp critical
            {
                std::cout<<"T"<<omp_get_thread_num()<<"Hitting found: "<<hit_found<<std::endl;
            }
        }
        */
        // Wenn wir alle Sets getrtoffen Haben mit 17 Clues, lösung an den solver weitergeben
        if (count == CLUE_LIMIT)
        {

         Grid verify_grid;
         std::fill(std::begin(verify_grid), std::end(verify_grid), 0);

        current_clues.ForEachCell([&](int idx) { verify_grid[idx] = original_grid[idx]; });

           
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
                return false;
            }
            else
            {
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
                                        consolidated_c2_state,consolidated_c3_state,consolidated_c4_state,consolidated_c5_state,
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

        UnavoidableSet next_clues = current_clues.WithClue(cell_index);
        UnavoidableSet next_dead_clues = dead_clues.Union(ctx.dead_masks[target_idx][cell_index]);
        Hitting_Vector_1280 next_uas_state;
        next_uas_state.clone_and_or(uas_state, ctx.uas_masks[cell_index]);

        if (consolidated)
        {
        Hitting_Vector_10240 next_consolidated_c2_state;
        Hitting_Vector_8192 next_consolidated_c3_state;
        Hitting_Vector_5120 next_consolidated_c4_state;
        Hitting_Vector_2560 next_consolidated_c5_state;

        next_consolidated_c2_state.clone_and_or(consolidated_c2_state,ctx.consolidated_c2_masks[cell_index]);
        next_consolidated_c3_state.clone_and_or(consolidated_c3_state,ctx.consolidated_c3_masks[cell_index]);
        next_consolidated_c4_state.clone_and_or(consolidated_c4_state,ctx.consolidated_c4_masks[cell_index]);
        next_consolidated_c5_state.clone_and_or(consolidated_c5_state,ctx.consolidated_c5_masks[cell_index]);

         if (solve_mhs_recursive(ctx, 
                                next_uas_state, c2_state, c3_state, c4_state, c5_state,
                                next_consolidated_c2_state,next_consolidated_c3_state,next_consolidated_c4_state,next_consolidated_c5_state,
                                next_clues, next_dead_clues, count + 1, original_grid, consolidated)) 
        {
            found = true;
        } 

       
        }
        else
        {
        Hitting_Vector next_c2_state;
        Hitting_Vector next_c3_state;
        Hitting_Vector next_c4_state;
        Hitting_Vector next_c5_state;

        next_c2_state.clone_and_or(c2_state,ctx.c2_masks[cell_index]);
        next_c3_state.clone_and_or(c3_state,ctx.c3_masks[cell_index]);
        next_c4_state.clone_and_or(c4_state,ctx.c4_masks[cell_index]);
        next_c5_state.clone_and_or(c5_state,ctx.c5_masks[cell_index]);

         if (solve_mhs_recursive(ctx, 
                                next_uas_state, next_c2_state, next_c3_state, next_c4_state, next_c5_state,
                                consolidated_c2_state,consolidated_c3_state,consolidated_c4_state,consolidated_c5_state,
                                next_clues, next_dead_clues, count + 1, original_grid, consolidated)) 
        {
            found = true;
        } 
        }
    });

    return found;
}