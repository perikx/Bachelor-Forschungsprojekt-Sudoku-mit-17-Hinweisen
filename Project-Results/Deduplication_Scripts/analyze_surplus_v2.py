"""
analyze_surplus_v2.py -- Compare user puzzles against known puzzles via MinLex
==============================================================================
The known 49,158 puzzle list is already in MinLex canonical form.
The user's puzzles are in raw form. We must canonicalize the user's puzzles
to MinLex form before comparison.

A 17-clue puzzle's MinLex form is the lexicographically smallest puzzle
obtainable by applying any Sudoku symmetry transformation:
  - Band permutations (3! = 6)
  - Row permutations within each band (3!^3 = 216)
  - Stack permutations (3! = 6)
  - Column permutations within each stack (3!^3 = 216)
  - Digit relabeling (first-seen -> 1,2,...)
  - Transposition (2)

Total structural: 2 * 6 * 216 * 6 * 216 = 3,359,232

For puzzles (with 0s for empty cells), 0 stays as 0 during relabeling.
"""

import itertools
import sys
from collections import defaultdict

# ============================================================
# PATHS
# ============================================================
KNOWN_PUZZLES_FILE = "17_Clue_Puzzles.txt"

USER_PUZZLE_FILES = [
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\Endergebnis - Kopie\17_Clue_Puzzles_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\alghero\17_Clue_Search\17_Clue_Puzzles_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\Nekton\17_Clue_Puzzles_Output.txt",
]

PERMS3 = list(itertools.permutations(range(3)))  # 6 permutations

# ============================================================
# MINLEX CANONICALIZATION FOR PUZZLES (with 0 = empty)
# ============================================================

def transpose_puzzle(grid):
    """Transpose a 9x9 puzzle (list of 81 ints, 0=empty)."""
    out = [0] * 81
    for r in range(9):
        for c in range(9):
            out[c * 9 + r] = grid[r * 9 + c]
    return out

def apply_transform(grid, band_perm, row_perms, stack_perm, col_perms):
    """Apply structural transformation. Returns list of 81 ints."""
    out = [0] * 81
    for bd in range(3):
        bs = band_perm[bd]
        rp = row_perms[bd]
        for rib in range(3):
            sr = bs * 3 + rp[rib]
            for sd in range(3):
                ss = stack_perm[sd]
                cp = col_perms[sd]
                for cis in range(3):
                    sc = ss * 3 + cp[cis]
                    di = (bd * 3 + rib) * 9 + sd * 3 + cis
                    out[di] = grid[sr * 9 + sc]
    return out

def relabel_puzzle(grid):
    """
    Relabel a puzzle: first non-zero digit seen -> 1, second -> 2, etc.
    Zeros (empty cells) stay as 0.
    Returns tuple for comparison.
    """
    mapping = {}
    next_label = 1
    out = [0] * 81
    for i in range(81):
        v = grid[i]
        if v == 0:
            out[i] = 0
        else:
            if v not in mapping:
                mapping[v] = next_label
                next_label += 1
            out[i] = mapping[v]
    return tuple(out)

def compute_minlex_puzzle(puzzle_str):
    """
    Compute MinLex canonical form of a 17-clue puzzle.
    Returns 81-char string with '.' for empty cells (matching known format).
    """
    grid = [int(c) for c in puzzle_str.replace('.', '0')]

    min_form = relabel_puzzle(grid)

    transposed = transpose_puzzle(grid)

    for src in (grid, transposed):
        for bp in PERMS3:
            for sp in PERMS3:
                for rp0 in PERMS3:
                    for rp1 in PERMS3:
                        for rp2 in PERMS3:
                            for cp0 in PERMS3:
                                for cp1 in PERMS3:
                                    for cp2 in PERMS3:
                                        t = apply_transform(
                                            src, bp, (rp0, rp1, rp2),
                                            sp, (cp0, cp1, cp2)
                                        )
                                        r = relabel_puzzle(t)
                                        if r < min_form:
                                            min_form = r
    
    # Convert to string with '.' for empty (matching known puzzle format)
    return ''.join('.' if d == 0 else str(d) for d in min_form)


# ============================================================
# LOADING
# ============================================================

def load_known_puzzles(filepath):
    """Load known puzzles (already in MinLex form with '.' for empty)."""
    puzzles = set()
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                puzzles.add(line[:81])
    return puzzles

def load_user_puzzles(filepaths):
    """Load user's raw puzzles (using '0' for empty)."""
    puzzles = set()
    total = 0
    for fp in filepaths:
        with open(fp, 'r') as f:
            for line in f:
                line = line.strip()
                if len(line) >= 81:
                    puzzles.add(line[:81])
                    total += 1
    return puzzles, total


# ============================================================
# MAIN
# ============================================================

def main():
    print("=" * 70)
    print("  17-Clue Puzzle Surplus Analysis (MinLex Canonicalization)")
    print("=" * 70)

    # Step 1: Load known puzzles (already MinLex)
    print("\n[1/4] Loading known 49,158 puzzles (already in MinLex form)...")
    known_puzzles = load_known_puzzles(KNOWN_PUZZLES_FILE)
    print(f"  Loaded {len(known_puzzles)} unique known puzzles")

    # Step 2: Load user puzzles (raw)
    print("\n[2/4] Loading user's search results (raw form)...")
    user_puzzles_raw, user_total = load_user_puzzles(USER_PUZZLE_FILES)
    print(f"  Total lines: {user_total}")
    print(f"  Unique raw puzzles: {len(user_puzzles_raw)}")
    print(f"  Duplicates removed: {user_total - len(user_puzzles_raw)}")

    # Step 3: Canonicalize user puzzles to MinLex
    print(f"\n[3/4] Canonicalizing {len(user_puzzles_raw)} puzzles to MinLex form...")
    print("  (3.36M symmetry transforms per puzzle -- this will take a while)")
    print("  Estimated time: ~27 min at 30 puzzles/sec")
    
    user_puzzles_minlex = set()
    raw_to_minlex = {}  # track mapping for analysis
    minlex_to_raws = defaultdict(list)  # reverse: which raw puzzles map to same minlex

    user_list = sorted(user_puzzles_raw)
    for i, raw_p in enumerate(user_list):
        ml = compute_minlex_puzzle(raw_p)
        user_puzzles_minlex.add(ml)
        raw_to_minlex[raw_p] = ml
        minlex_to_raws[ml].append(raw_p)
        
        if (i + 1) % 50 == 0:
            pct = (i + 1) / len(user_list) * 100
            print(f"\r  Canonicalized {i+1}/{len(user_list)} ({pct:.1f}%)...", end="", flush=True)

    print(f"\r  Canonicalized {len(user_list)}/{len(user_list)} (100.0%)")
    print(f"\n  Unique MinLex puzzles from user: {len(user_puzzles_minlex)}")
    
    # Check how many raw puzzles collapsed to same minlex (symmetry duplicates)
    collisions = sum(1 for ml, raws in minlex_to_raws.items() if len(raws) > 1)
    collapsed = len(user_puzzles_raw) - len(user_puzzles_minlex)
    print(f"  Raw puzzles that collapsed (symmetry equivalents): {collapsed}")
    print(f"  MinLex forms with multiple raw sources: {collisions}")

    # Step 4: Compare
    print(f"\n[4/4] Comparing canonicalized sets...")
    
    surplus = user_puzzles_minlex - known_puzzles
    missing = known_puzzles - user_puzzles_minlex
    overlap = user_puzzles_minlex & known_puzzles

    print(f"\n  Known MinLex puzzles:       {len(known_puzzles)}")
    print(f"  User MinLex puzzles:        {len(user_puzzles_minlex)}")
    print(f"  Overlap (exact match):      {len(overlap)}")
    print(f"  Surplus (user only):        {len(surplus)}")
    print(f"  Missing (known only):       {len(missing)}")

    # Results
    print("\n" + "=" * 70)
    print("  RESULTS")
    print("=" * 70)

    if len(surplus) == 0 and len(missing) == 0:
        print("\n  PERFECT MATCH!")
        print(f"  Your search found exactly the known 49,158 puzzles.")
        print(f"  The original surplus of 15 was caused by symmetry-equivalent")
        print(f"  puzzles found from different input grids being counted separately.")
    elif len(surplus) == 0 and len(missing) > 0:
        print(f"\n  Your search is MISSING {len(missing)} known puzzles.")
        print(f"  No genuinely new puzzles found.")
    elif len(surplus) > 0 and len(missing) == 0:
        print(f"\n  *** POTENTIALLY {len(surplus)} NEW 17-CLUE PUZZLES ***")
    else:
        print(f"\n  Mixed results:")
        print(f"    {len(surplus)} potentially new puzzles")
        print(f"    {len(missing)} known puzzles missing from your search")

    if surplus:
        print(f"\n  --- SURPLUS PUZZLES (MinLex form) ---")
        for i, sp in enumerate(sorted(surplus)):
            raws = minlex_to_raws[sp]
            print(f"\n  [{i+1}] MinLex: {sp}")
            for rp in raws:
                print(f"       Raw:    {rp}")

    if missing:
        print(f"\n  --- MISSING PUZZLES (first 20 of {len(missing)}) ---")
        for i, mp in enumerate(sorted(missing)[:20]):
            print(f"  [{i+1}] {mp}")
        if len(missing) > 20:
            print(f"  ... and {len(missing) - 20} more")

    # Show symmetry collisions (the interesting part)
    if collisions > 0:
        print(f"\n  --- SYMMETRY COLLISIONS (puzzles that mapped to same MinLex) ---")
        collision_count = 0
        for ml, raws in sorted(minlex_to_raws.items()):
            if len(raws) > 1:
                collision_count += 1
                if collision_count <= 20:
                    print(f"\n  MinLex: {ml}")
                    for rp in raws:
                        print(f"    Raw: {rp}")
        if collision_count > 20:
            print(f"\n  ... and {collision_count - 20} more collision groups")

    # Save full results
    results_file = "surplus_analysis_v2_results.txt"
    with open(results_file, 'w') as f:
        f.write("17-Clue Puzzle Surplus Analysis Results (MinLex)\n")
        f.write("=" * 50 + "\n\n")
        f.write(f"Known MinLex puzzles:  {len(known_puzzles)}\n")
        f.write(f"User raw puzzles:      {len(user_puzzles_raw)}\n")
        f.write(f"User MinLex puzzles:   {len(user_puzzles_minlex)}\n")
        f.write(f"Overlap:               {len(overlap)}\n")
        f.write(f"Surplus:               {len(surplus)}\n")
        f.write(f"Missing:               {len(missing)}\n")
        f.write(f"Symmetry collisions:   {collapsed}\n\n")

        if surplus:
            f.write("SURPLUS PUZZLES:\n")
            for sp in sorted(surplus):
                raws = minlex_to_raws[sp]
                f.write(f"  MinLex: {sp}\n")
                for rp in raws:
                    f.write(f"    Raw:  {rp}\n")
            f.write("\n")

        if missing:
            f.write(f"MISSING PUZZLES ({len(missing)}):\n")
            for mp in sorted(missing):
                f.write(f"  {mp}\n")

        f.write(f"\nSYMMETRY COLLISIONS ({collisions}):\n")
        for ml, raws in sorted(minlex_to_raws.items()):
            if len(raws) > 1:
                f.write(f"  MinLex: {ml}\n")
                for rp in raws:
                    f.write(f"    Raw:  {rp}\n")

    print(f"\n  Full results saved to: {results_file}")


if __name__ == "__main__":
    main()
