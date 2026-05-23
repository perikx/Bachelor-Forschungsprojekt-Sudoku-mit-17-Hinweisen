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

## Folder Structure

```
Project-Results/
├── README.md                          ← This file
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
├── Deduplication_Scripts/             ← Python scripts used for analysis and deduplication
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
│   └── debug_minlex.py                (debugging tool for MinLex canonicalization)
│
├── Analysis_Results/                  ← Output produced by the analysis scripts
│   └── comparison_results.txt         (final MinLex comparison: 49,158 match, 0 surplus)
│
└── data/                              ← Auxiliary data used by the search algorithm
    ├── Band_dist.txt                  (band distribution statistics)
    └── pruning_data.txt               (pruning data for the Band-Clues approach)
```
