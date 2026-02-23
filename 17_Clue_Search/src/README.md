# 17-Clue Sudoku Hitting Set Searcher

A C++ implementation of an exhaustive Hitting Set algorithm for finding all 17-clue sudoku puzzles within a given solution grid. Based on the paper *"There is no 16-Clue Sudoku"* by McGuire, Tugemann & Civario (2013), adapted for 17-clue search.

---

## How It Works

### The Core Idea

A completed sudoku grid contains regions called **unavoidable sets** — subsets of cells where, if you erase all of them, the remaining grid has multiple valid completions. Any valid puzzle must include at least one clue from every unavoidable set.

Finding all 17-clue puzzles in a grid is therefore equivalent to finding all **hitting sets of size 17**: sets of 17 cells that intersect every unavoidable set. This is the NP-complete problem the algorithm solves.

---

## Setup Phase

Before the search begins, several data structures are precomputed:

**Unavoidable Sets** are found via blueprint pattern matching. A library of pre-catalogued unavoidable set shapes (up to size 12) is matched against the grid and all its equivalent permutations. The result is a list of ~300–500 unavoidable sets, each stored as a 128-bit bitset of cell indices.

**Cliques** are groups of pairwise disjoint unavoidable sets. Their union requires *at least d clues* where *d* is the clique size. Cliques of size 2–5 are precomputed and used to prune the search tree early.

**Hit Masks** are a precomputed inverted index: for each of the 81 cells, a binary vector records which unavoidable sets contain that cell. When a clue is placed at cell *c*, updating the search state is a single bitwise OR rather than a linear scan — reducing an O(N) operation to effectively O(1).

**Dead Masks** are precomputed to ensure each hitting set is found exactly once. When branching on an unavoidable set and picking cell *c*, all smaller-indexed cells in that set are marked "dead" for the current branch, preventing duplicate enumeration.

---

## The Search

The recursive backtracking search builds a 17-clue set one cell at a time:

- **Clique Pruning** — If fewer remaining clue slots exist than the degree of an unhit clique, backtrack immediately. (e.g. if only 1 clue remains but a size-2 clique is unhit, it's impossible to satisfy.)
- **Effective Size Heuristic** — Always branch on the unavoidable set with the fewest *alive* (non-dead) cells, minimizing the branching factor.
- **Dead Clues** — Cells marked dead in the current branch are skipped, ensuring each hitting set is enumerated exactly once.
- **Consolidation** — After the first several clues are placed, already-hit sets are dropped and the hitting vectors are rebuilt at a shorter length, speeding up the innermost loops.

Each candidate 17-clue set found is verified through **BBSudoku** to confirm it uniquely determines the grid, since the search works with only a subset of all unavoidable sets.

---

## Hitting Vectors

The `Hitting_Vector_*` types (`Hitting_Vector_1280`, `_2560`, `_5120`, `_8192`, `_10240`) are fixed-width bitsets that track which sets have been hit so far. Different sizes are used for the base unavoidable sets versus each degree of clique, keeping each as small as possible for cache efficiency.

---

## References

McGuire, G., Tugemann, B., & Civario, G. (2013). *There is no 16-Clue Sudoku: Solving the Sudoku Minimum Number of Clues Problem via Hitting Set Enumeration.* https://arxiv.org/abs/1201.0749