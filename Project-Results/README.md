# Project Results — 17-Clue Sudoku Search

This folder contains all artifacts produced by our exhaustive search for 17-clue Sudoku puzzles, conducted as part of the Bachelor Research Project. The search ran on two remote servers (`alghero` and `nekton`) across three runs and ultimately reproduced the entire known set of **49,158 unique 17-clue Sudoku puzzles**.

---

## Results

### Step 1 — Raw Search Output

The search found puzzles across three runs:

| Run | Server | Grids Searched | Puzzles Found |
|---|---|---|---|
| Run 1 | nekton | 23,153 | **24,610** |
| Run 2 | alghero | 9,262 | **9,869** |
| Run 2 | nekton | 13,890 | **14,728** |
| **Total** | | **46,305** | **49,207** |

### Step 2 — Exact-String Deduplication

Of the 49,207 raw puzzle lines, **34 were exact-string duplicates** (the same puzzle found from multiple solution grids within the same run). After removal:

| | Count |
|---|---|
| Raw puzzle lines | 49,207 |
| Exact duplicates removed | −34 |
| **Unique puzzles (raw strings)** | **49,173** |

### Step 3 — MinLex Canonicalization

49,173 unique raw strings still exceeded the known count of 49,158 by 15. To resolve this, we applied a **MinLex canonicalizer** — a tool that maps every Sudoku puzzle to its lexicographically smallest equivalent form across all 3,359,232 possible Sudoku symmetries (row/column/band/stack permutations and digit relabeling). Puzzles that look different as raw strings but are structurally identical collapse to the same MinLex form.

| | Count |
|---|---|
| Unique raw puzzles | 49,173 |
| Symmetry-equivalent pairs collapsed | −15 |
| **Unique puzzles (MinLex canonical)** | **49,158** |

**Conclusion:** Our search successfully reproduced all 49,158 known 17-clue Sudoku puzzles. The 15 extra raw strings were symmetry-equivalent duplicates — structurally the same puzzle in a different orientation or digit labeling. No new puzzles were discovered and none were missed.

---

## Search Runtime & Performance

Our search algorithm follows **McGuire et al.'s approach** for proving the non-existence of 16-clue Sudoku puzzles, adapted here to enumerate all 17-clue puzzles. The method works by: (1) generating all essentially different (ED) solution grids, (2) computing unavoidable sets (UAS) for each grid, and (3) searching for minimum hitting sets of size 17 that yield a valid unique-solution puzzle. This is **not** a brute-force enumeration of all possible 17-clue subsets — it leverages UAS structure to prune the search space.

However, our current implementation is **not yet efficient enough** to search all 5.47 billion ED grids in reasonable time. Algorithmic improvements and low-level performance optimizations are needed to bring the per-grid cost down significantly.

| Metric | Value |
|---|---|
| Total wall time | **2,358.6 h** (~98.3 days) |
| Total CPU time (24 threads) | **~56,600 CPU-h** (~6.5 CPU-years) |
| Grids searched | 46,305 of 5,472,730,538 ED grids |
| Average wall time per grid | ~183 s |
| Avg. puzzles found per grid | 1.063 |

| Run | Wall Time | Avg. per Grid |
|---|---|---|
| Run 1 — Nekton | 1,096.9 h (45.7 days) | 170.6 s |
| Run 2 — Alghero | 604.3 h (25.2 days) | 234.9 s |
| Run 2 — Nekton | 657.4 h (27.4 days) | 170.4 s |

**Hardware:** Intel Xeon E5-2630 v2 @ 2.60 GHz, 2×6 cores / 24 threads, 30 MB L3 cache (nekton).

---

## UAS-4 Sampling & Computational Estimate

Two independent random samples of **1,000,000 grids** each (out of 5.47 billion ED grids) were drawn and their UAS-4 count (number of unavoidable sets of size 4) was computed.

| Metric | Sample 1 | Sample 2 |
|---|---|---|
| UAS-4 mean | 11.574 | 11.582 |
| UAS-4 min / max | 0 / 30 | 0 / 29 |
| Grids with UAS-4 = 0 | 69 (0.0069%) | 59 (0.0059%) |
| Wall time (24 threads) | 3,784 s | 3,817 s |
| CPU time per grid | 0.091 s | 0.092 s |

The UAS-4 distribution is approximately **normal** (bell-shaped), peaking at UAS-4 = 11 with ~11.2% of grids. Both samples are highly consistent, confirming the estimate is stable.

**Projected full-search time** (based on per-UAS-class historical runtimes): **~193,000 CPU-years** on Nekton hardware. This confirms the current algorithm is far too slow for a complete search and must be improved both algorithmically and in implementation before tackling all 5.47 billion grids.

**Grids with zero UAS-4:** Only ~0.006% of all grids have no small unavoidable sets at all. Projected globally, this translates to ~350,000 grids — a tiny fraction, but these are the hardest to prune and the most expensive to search.

---

## Band & Stack Structural Analysis

A C++ analysis tool (`analyze_band_stack.cpp`) was built to determine which of the 416 canonical MinLex bands compose the 49,158 known 17-clue solution grids, both as row-bands and as column-stacks. Results are in `data/17_Clue_Band_Stack_Analysis.txt`.

### Most Prevalent Bands

| Rank | Band ID | minClues | As Top Band | Total (all positions) | Global % | Overrepresentation |
|---|---|---|---|---|---|---|
| 1 | **19** | 3 | 5.20% | 2.07% | 1.62% | **3.2×** |
| 2 | **5** | 4 | 4.65% | 1.59% | 1.76% | 2.6× |
| 3 | **21** | 3 | 4.44% | 1.86% | 1.56% | 2.8× |
| 4 | **23** | 3 | 4.25% | 1.82% | 1.56% | 2.7× |
| 5 | **10** | 3 | 3.49% | 1.23% | 0.85% | **4.1×** |

Band 19 is the single most represented band overall; Band 10 has the highest overrepresentation ratio among the top bands.

### Coupling with Minimum Clue Requirements (minClues)

Each of the 416 canonical bands has a **minimum number of clues** it requires to be uniquely identified (computed via MHS on the band's unavoidable sets). This ranges from 2 to 6.

| minClues | Bands | Share in 17-Clue | Share Globally | Enrichment |
|---|---|---|---|---|
| **2** | 23 | **8.59%** | 1.97% | **4.37×** |
| **3** | 210 | **60.94%** | 42.38% | **1.44×** |
| 4 | 139 | 27.97% | 45.39% | 0.62× |
| 5 | 38 | 2.47% | 10.23% | 0.24× |
| 6 | 6 | 0.03% | 0.04% | 0.84× |

**Key insight:** Bands requiring only 2–3 clues make up **69.5%** of all bands in 17-clue puzzles but only **44.3%** globally — a strong enrichment. Bands requiring 5+ clues are severely depleted (<3% vs 10.3%). The clue budget constraint (17 clues across 3 bands × 2 orientations) is a primary structural driver of which grids can harbour 17-clue puzzles.

### Most Common Combinations

- **3-band set:** `{13, 21, 167}` appears in 29 grids — the most frequent unordered band triple.
- **3-stack set:** `{350, 377, 380}` appears in 29 grids.
- **6-element (B+S):** `(13,167,21 | 380,377,175)` appears in 29 grids — the most frequent full grid signature.
- **Pairwise co-occurrence:** Band 19 + Stack 23 co-occur in 136 grids (~0.28%), the most frequent band–stack pair.

### Band Distribution in Global Grid Space

Of the 416 canonical bands, **401 produce at least one ED grid** and 15 produce zero. The distribution is highly skewed — the top 10 bands cover ~15% of all 5.47 billion grids, while the top 50 cover ~54%.

---

## Band-Clue Pruning Effectiveness

A fast **band/stack-clues pruning** pass was tested on **all 5,472,730,538 ED grids**. For each grid, the minimum clues needed for all three bands are summed, and the minimum clues needed for all three stacks are summed. If **either** sum exceeds 17 (e.g., `Clues(Band1) + Clues(Band2) + Clues(Band3) > 17` or the same for stacks), the grid is immediately discarded.

| | Count |
|---|---|
| Grids evaluated | 5,472,730,538 |
| Pruned (band or stack minClues > 17) | 47,169 |
| **Remaining after pruning** | **5,472,683,369** |
| **Pruning rate** | **0.00086%** |
| Time elapsed | 699.6 s |

The pruning strategy turned out to be **far less effective than expected** — only ~47,000 grids out of 5.47 billion were eliminated. This is because most bands and stacks have low minClues values (2–3), so even the sum across 3 bands or 3 stacks rarely exceeds 17. While the pruning is essentially free (O(1) per grid via hash-table lookups), it removes a negligible fraction. More advanced pruning strategies would be needed to meaningfully reduce the search space.

---

## Where to Look for More 17-Clue Puzzles

Based on the structural data extracted from all 49,158 known 17-clue puzzles, future searches could be **prioritized** by focusing on grids with the following characteristics:

### 1. Favour Low-minClues Bands

Grids whose bands all require very few clues are vastly more likely to contain 17-clue puzzles. Bands with minClues = 2 are enriched **4.37×** and minClues = 3 are enriched **1.44×** in the known puzzle set. Conversely, grids containing bands with minClues ≥ 5 are almost never found among 17-clue puzzles (<3% of all band occurrences). A grid where the sum of minClues across its 3 bands is ≤ 9 (leaving ≥ 8 clues for the remaining structure) is a strong candidate.

### 2. Prioritize Overrepresented Bands

The top bands by overrepresentation ratio in 17-clue puzzles are:

| Band ID | minClues | Overrepresentation (Top Band) |
|---|---|---|
| 16 | 3 | 4.23× |
| 10 | 3 | 4.08× |
| 8 | 4 | 3.93× |
| 28 | 2 | 3.71× |
| 14 | 4 | 3.58× |
| 12 | 4 | 3.42× |
| 30 | 3 | 3.31× |
| 19 | 3 | 3.21× |

Grids built from these bands are disproportionately likely to harbour 17-clue puzzles. Searching grids with Band 10, 16, or 28 as the top band first would yield the highest per-grid hit rate.

### 3. Target Low UAS-4 Grids

Grids with **few unavoidable sets of size 4** (UAS-4 = 0–3) are the rarest (~0.5% of all grids) but are the most promising for 17-clue puzzles, as having fewer small unavoidable sets means less constraint overlap — making it easier for a sparse 17-clue set to hit all unavoidable sets. Only ~350,000 grids globally are estimated to have UAS-4 = 0.

### 4. Look at Rare High-ID Bands

Several rare bands (IDs > 350) that are nearly absent from the global grid distribution appear **massively** overrepresented in 17-clue puzzles. For example, Band 400 has only 1 grid globally but appears 247 times as a band in 17-clue puzzle solutions. These rare bands with extreme enrichment ratios may point to structurally special grid families worth investigating.

### 5. Explore Known Combination Hotspots

The most common band triples (`{13, 21, 167}` — 29 grids, `{9, 22, 116}` — 21 grids) and pairwise co-occurrences (Band 19 + Stack 23 — 136 grids) reveal structural "families" of 17-clue puzzles. Grids sharing these band signatures but not yet searched should be prioritized.

---

## Folder Structure

```
Project-Results/
├── README.md                          
├── Raw_Search_Output/                 ← Server output, exactly as produced during the search
│   ├── Run_1_Nekton_23k/              ← Run 1: 23,153 grids on server "nekton" → 24,610 puzzles
│   │   ├── 17_Candidates_1.bin        (input grids, nibble-packed binary)
│   │   ├── 17_Clue_Puzzles_Output.txt (24,610 puzzle lines)
│   │   ├── 17_Clue_Solutions_Output.txt (puzzle+solution pairs)
│   │   ├── Grids_time_nekton_1.txt    (per-grid progress log)
│   │   └── 17_Clue_Searcher           (compiled searcher binary)
│   │
│   └── Run_2_Alghero_Nekton/          ← Run 2: two servers in parallel
│       ├── alghero/17_Clue_Search/    ← Server "alghero": 9,262 grids → 9,869 puzzles
│       │   ├── alghero.bin
│       │   ├── 17_Clue_Puzzles_Output.txt
│       │   ├── 17_Clue_Solutions_Output.txt
│       │   └── Grids_time_alghero_2.txt
│       └── Nekton/                    ← Server "nekton": 13,890 grids → 14,728 puzzles
│           ├── nekton.bin
│           ├── 17_Clue_Puzzles_Output.txt
│           ├── 17_Clue_Solutions_Output.txt
│           └── Grids_time_nekton_2.txt
│
├── Final_Puzzles/                     ← The cleaned final puzzle lists
│   ├── Unique_17_Clue_Puzzles_Found_Raw.txt      (49,173 unique raw puzzles, after −34 exact dupes)
│   └── Unique_17_Clue_Puzzles_Found_MinLex.txt   (49,158 unique puzzles in MinLex canonical form)
│
├── Canonicalization/                  ← Intermediate data from the MinLex comparison step
│   ├── our_puzzles_merged.txt         (all 49,207 found puzzles merged before deduplication)
│   ├── our_puzzles_minlex.txt         (MinLex forms of our puzzles)
│   ├── our_puzzles_minlex_v2.txt      (revised MinLex forms)
│   └── known_puzzles_our_minlex.txt   (the 49,158 known puzzles re-canonicalized with our tool)
│
├── Scripts/                           ← Scripts used for analysis, deduplication, and parsing
│   ├── find_duplicates.py             (finds exact-string duplicate puzzles across output files)
│   ├── cross_check_grids.py           (cross-validates solution files vs. Grids_time logs)
│   ├── check_bin_duplicates.py        (checks .bin input files for duplicate grids)
│   ├── read_sudoku.py                 (utility: reads and unpacks nibble-packed .bin files)
│   ├── merge_and_dedup.py             (merges all output files and removes duplicates)
│   ├── extract_unique.py              (extracts the unique puzzle set)
│   ├── compare_minlex.py              (compares MinLex forms of our puzzles vs. known list)
│   ├── analyze_surplus.py             (investigates the 15-puzzle surplus)
│   ├── analyze_surplus_v2.py          (revised surplus analysis)
│   ├── investigate_discrepancy.py     (deep-dives into specific discrepancy cases)
│   ├── convert_to_Grids.py            (converts puzzle format for grid comparison)
│   ├── check_relabeling.py            (checks equivalence under digit relabeling)
│   ├── debug_minlex.py                (debugging tool for MinLex canonicalization)
│   ├── analyze_band_stack.cpp         (C++ tool for band/stack structural analysis)
│   └── analyze_band_stack_dist.py     (Python prototype of band/stack analysis)
│
├── Analysis_Results/                  ← Output produced by the analysis scripts
│   ├── comparison_results.txt         (final MinLex comparison: 49,158 match, 0 surplus)
│   └── 17_Clue_Band_Stack_Analysis.txt (full band/stack distribution with minClues coupling)
│
└── data/                              ← Auxiliary data used for searches and sampling
    ├── Band_dist.txt                  (distribution of 5.47B ED grids across 416 canonical bands)
    ├── Specs.txt                      (server hardware specifications)
    ├── pruning_data.txt               (band-clues pruning effectiveness)
    ├── sampling/                      ← UAS-4 sampling run 1 (1M grids)
    │   ├── sample_results.txt
    │   ├── sampled_grids.bin
    │   └── sampled_indices.txt
    └── sampling_2/                    ← UAS-4 sampling run 2 (1M grids)
        ├── sample_results.txt
        ├── sampled_grids.bin
        └── sampled_indices.txt
```
