"""
analyze_surplus_v2.py — Compare found puzzles against known puzzles via MinLex
==============================================================================
The known 49,158 puzzle list is already in MinLex canonical form.
Found puzzles are in raw form and must be canonicalized before comparison.

MinLex form: lexicographically smallest puzzle obtainable by applying any
Sudoku symmetry (band/stack/row/column permutations + digit relabeling +
transposition). Total: 2 * 6 * 216 * 6 * 216 = 3,359,232 transforms.
"""

import itertools
from collections import defaultdict

KNOWN_PUZZLES_FILE = "17_Clue_Puzzles.txt"

PUZZLE_FILES = [
    "../Raw_Search_Output/Run_1_Nekton_23k/17_Clue_Puzzles_Output.txt",
    "../Raw_Search_Output/Run_2_Alghero_Nekton/alghero/17_Clue_Search/17_Clue_Puzzles_Output.txt",
    "../Raw_Search_Output/Run_2_Alghero_Nekton/Nekton/17_Clue_Puzzles_Output.txt",
]

PERMS3 = list(itertools.permutations(range(3)))


def transpose_puzzle(grid):
    out = [0] * 81
    for r in range(9):
        for c in range(9):
            out[c * 9 + r] = grid[r * 9 + c]
    return out


def apply_transform(grid, band_perm, row_perms, stack_perm, col_perms):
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
                    out[(bd * 3 + rib) * 9 + sd * 3 + cis] = grid[sr * 9 + sc]
    return out


def relabel_puzzle(grid):
    mapping = {}
    next_label = 1
    out = [0] * 81
    for i, v in enumerate(grid):
        if v != 0:
            if v not in mapping:
                mapping[v] = next_label
                next_label += 1
            out[i] = mapping[v]
    return tuple(out)


def compute_minlex_puzzle(puzzle_str):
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
                                        t = apply_transform(src, bp, (rp0, rp1, rp2), sp, (cp0, cp1, cp2))
                                        r = relabel_puzzle(t)
                                        if r < min_form:
                                            min_form = r

    return ''.join('.' if d == 0 else str(d) for d in min_form)


def load_known_puzzles(filepath):
    puzzles = set()
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                puzzles.add(line[:81])
    return puzzles


def load_puzzles(filepaths):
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


def main():
    print("=" * 70)
    print("  17-Clue Puzzle Surplus Analysis (MinLex Canonicalization)")
    print("=" * 70)

    print("\n[1/4] Loading known 49,158 puzzles...")
    known_puzzles = load_known_puzzles(KNOWN_PUZZLES_FILE)
    print(f"  Loaded {len(known_puzzles)} unique known puzzles")

    print("\n[2/4] Loading search results (raw form)...")
    raw_puzzles, raw_total = load_puzzles(PUZZLE_FILES)
    print(f"  Total lines: {raw_total}")
    print(f"  Unique raw puzzles: {len(raw_puzzles)}")
    print(f"  Duplicates removed: {raw_total - len(raw_puzzles)}")

    print(f"\n[3/4] Canonicalizing {len(raw_puzzles)} puzzles to MinLex form...")
    print("  (3.36M symmetry transforms per puzzle -- this will take a while)")

    puzzles_minlex = set()
    raw_to_minlex = {}
    minlex_to_raws = defaultdict(list)

    raw_list = sorted(raw_puzzles)
    for i, raw_p in enumerate(raw_list):
        ml = compute_minlex_puzzle(raw_p)
        puzzles_minlex.add(ml)
        raw_to_minlex[raw_p] = ml
        minlex_to_raws[ml].append(raw_p)

        if (i + 1) % 50 == 0:
            pct = (i + 1) / len(raw_list) * 100
            print(f"\r  Canonicalized {i+1}/{len(raw_list)} ({pct:.1f}%)...", end="", flush=True)

    print(f"\r  Canonicalized {len(raw_list)}/{len(raw_list)} (100.0%)")
    print(f"\n  Unique MinLex puzzles: {len(puzzles_minlex)}")

    collisions = sum(1 for raws in minlex_to_raws.values() if len(raws) > 1)
    collapsed = len(raw_puzzles) - len(puzzles_minlex)
    print(f"  Symmetry duplicates collapsed: {collapsed}")
    print(f"  MinLex forms with multiple raw sources: {collisions}")

    print(f"\n[4/4] Comparing canonicalized sets...")

    surplus = puzzles_minlex - known_puzzles
    missing = known_puzzles - puzzles_minlex
    overlap = puzzles_minlex & known_puzzles

    print(f"\n  Known MinLex puzzles:  {len(known_puzzles)}")
    print(f"  Found MinLex puzzles:  {len(puzzles_minlex)}")
    print(f"  Overlap (exact match): {len(overlap)}")
    print(f"  Surplus (found only):  {len(surplus)}")
    print(f"  Missing (known only):  {len(missing)}")

    print("\n" + "=" * 70)
    print("  RESULTS")
    print("=" * 70)

    if len(surplus) == 0 and len(missing) == 0:
        print("\n  PERFECT MATCH!")
        print(f"  All 49,158 known puzzles reproduced exactly.")
        print(f"  The original surplus of {collapsed} was caused by symmetry-equivalent")
        print(f"  puzzles from different input grids being counted separately.")
    elif len(surplus) == 0 and len(missing) > 0:
        print(f"\n  MISSING {len(missing)} known puzzles. No genuinely new puzzles found.")
    elif len(surplus) > 0 and len(missing) == 0:
        print(f"\n  *** POTENTIALLY {len(surplus)} NEW 17-CLUE PUZZLES ***")
    else:
        print(f"\n  Mixed results: {len(surplus)} potentially new, {len(missing)} missing")

    if surplus:
        print(f"\n--- SURPLUS PUZZLES (MinLex form) ---")
        for i, sp in enumerate(sorted(surplus)):
            print(f"\n  [{i+1}] MinLex: {sp}")
            for rp in minlex_to_raws[sp]:
                print(f"       Raw:    {rp}")

    if missing:
        print(f"\n--- MISSING PUZZLES (first 20 of {len(missing)}) ---")
        for i, mp in enumerate(sorted(missing)[:20]):
            print(f"  [{i+1}] {mp}")
        if len(missing) > 20:
            print(f"  ... and {len(missing) - 20} more")

    if collisions > 0:
        print(f"\n--- SYMMETRY COLLISIONS ---")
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

    results_file = "surplus_analysis_v2_results.txt"
    with open(results_file, 'w') as f:
        f.write("17-Clue Puzzle Surplus Analysis Results (MinLex)\n")
        f.write("=" * 50 + "\n\n")
        f.write(f"Known MinLex puzzles:  {len(known_puzzles)}\n")
        f.write(f"Raw puzzles:           {len(raw_puzzles)}\n")
        f.write(f"Found MinLex puzzles:  {len(puzzles_minlex)}\n")
        f.write(f"Overlap:               {len(overlap)}\n")
        f.write(f"Surplus:               {len(surplus)}\n")
        f.write(f"Missing:               {len(missing)}\n")
        f.write(f"Symmetry collisions:   {collapsed}\n\n")

        if surplus:
            f.write("SURPLUS PUZZLES:\n")
            for sp in sorted(surplus):
                f.write(f"  MinLex: {sp}\n")
                for rp in minlex_to_raws[sp]:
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
