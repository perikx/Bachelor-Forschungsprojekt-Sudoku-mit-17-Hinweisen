"""
analyze_surplus.py — Identify the surplus 17-clue puzzles and check via symmetry
=================================================================================
Loads found and known puzzles, identifies surplus/missing, then checks each
surplus puzzle against the known set using all 3,359,232 Sudoku symmetries.
"""

import os
import itertools
from collections import defaultdict

KNOWN_PUZZLES_FILE = r"17_Clue_Puzzles.txt"

PUZZLE_FILES = [
    "../Raw_Search_Output/Run_1_Nekton_23k/17_Clue_Puzzles_Output.txt",
    "../Raw_Search_Output/Run_2_Alghero_Nekton/alghero/17_Clue_Search/17_Clue_Puzzles_Output.txt",
    "../Raw_Search_Output/Run_2_Alghero_Nekton/Nekton/17_Clue_Puzzles_Output.txt",
]

SOLUTION_FILES = [
    "../Raw_Search_Output/Run_1_Nekton_23k/17_Clue_Solutions_Output.txt",
    "../Raw_Search_Output/Run_2_Alghero_Nekton/alghero/17_Clue_Search/17_Clue_Solutions_Output.txt",
    "../Raw_Search_Output/Run_2_Alghero_Nekton/Nekton/17_Clue_Solutions_Output.txt",
]

PERMS3 = list(itertools.permutations([0, 1, 2]))


def normalize_puzzle(p):
    return p.strip().replace('.', '0')


def load_known_puzzles(filepath):
    puzzles = set()
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                puzzles.add(normalize_puzzle(line[:81]))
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


def load_solutions(filepaths):
    puzzle_to_solution = {}
    for fp in filepaths:
        with open(fp, 'r') as f:
            for line in f:
                line = line.strip()
                if ',' in line:
                    parts = line.split(',')
                    if len(parts) >= 2 and len(parts[0]) >= 81 and len(parts[1]) >= 81:
                        puzzle_to_solution[parts[0][:81]] = parts[1][:81]
    return puzzle_to_solution


def transpose_grid(grid):
    out = [0] * 81
    for r in range(9):
        for c in range(9):
            out[c * 9 + r] = grid[r * 9 + c]
    return out


def apply_transformation(grid, band_perm, row_perms, stack_perm, col_perms):
    out = [0] * 81
    for band_dst in range(3):
        band_src = band_perm[band_dst]
        rp = row_perms[band_dst]
        for row_in_band in range(3):
            src_row = band_src * 3 + rp[row_in_band]
            for stack_dst in range(3):
                stack_src = stack_perm[stack_dst]
                cp = col_perms[stack_dst]
                for col_in_stack in range(3):
                    src_col = stack_src * 3 + cp[col_in_stack]
                    dst_idx = (band_dst * 3 + row_in_band) * 9 + stack_dst * 3 + col_in_stack
                    out[dst_idx] = grid[src_row * 9 + src_col]
    return out


def relabel_grid(grid):
    mapping = {}
    next_label = 1
    out = [0] * 81
    for i, val in enumerate(grid):
        if val != 0:
            if val not in mapping:
                mapping[val] = next_label
                next_label += 1
            out[i] = mapping[val]
    return tuple(out)


def grid_to_string(grid):
    return ''.join(str(d) for d in grid)


def string_to_grid(s):
    return [int(c) for c in s]


def get_clue_pattern(puzzle_str):
    return frozenset(i for i in range(81) if puzzle_str[i] != '0')


def get_clue_count(puzzle_str):
    return sum(1 for c in puzzle_str if c not in ('0', '.'))


def check_digit_permutation_match(puzzle_a, puzzle_b):
    mapping = {}
    reverse_mapping = {}
    for i in range(81):
        a_val, b_val = puzzle_a[i], puzzle_b[i]
        if a_val == '0' and b_val == '0':
            continue
        if a_val == '0' or b_val == '0':
            return None
        if a_val in mapping:
            if mapping[a_val] != b_val:
                return None
        else:
            if b_val in reverse_mapping and reverse_mapping[b_val] != a_val:
                return None
            mapping[a_val] = b_val
            reverse_mapping[b_val] = a_val
    return mapping


def find_symmetry_match(surplus_puzzle, known_by_pattern):
    grid = string_to_grid(surplus_puzzle)
    for phase_name, src in [("original", grid), ("transposed", transpose_grid(grid))]:
        for bp in PERMS3:
            for sp in PERMS3:
                for rp0 in PERMS3:
                    for rp1 in PERMS3:
                        for rp2 in PERMS3:
                            for cp0 in PERMS3:
                                for cp1 in PERMS3:
                                    for cp2 in PERMS3:
                                        transformed = apply_transformation(
                                            src, bp, (rp0, rp1, rp2), sp, (cp0, cp1, cp2)
                                        )
                                        t_str = grid_to_string(transformed)
                                        pattern = get_clue_pattern(t_str)
                                        if pattern in known_by_pattern:
                                            for known in known_by_pattern[pattern]:
                                                mapping = check_digit_permutation_match(t_str, known)
                                                if mapping is not None:
                                                    return known, f"{phase_name}, bands={bp}, stacks={sp}"
    return None, None


def main():
    print("=" * 70)
    print("  17-Clue Puzzle Surplus Analysis")
    print("=" * 70)

    print("\n[1/5] Loading known 49,158 puzzles...")
    known_puzzles = load_known_puzzles(KNOWN_PUZZLES_FILE)
    print(f"  Loaded {len(known_puzzles)} unique known puzzles")

    print("\n[2/5] Loading search results...")
    found_puzzles, found_total = load_puzzles(PUZZLE_FILES)
    print(f"  Total lines: {found_total}")
    print(f"  Unique puzzles: {len(found_puzzles)}")
    print(f"  Duplicates removed: {found_total - len(found_puzzles)}")

    print("\n[3/5] Loading solution mappings...")
    solutions = load_solutions(SOLUTION_FILES)
    print(f"  Loaded {len(solutions)} puzzle->solution mappings")

    print("\n[4/5] Comparing puzzle sets...")
    surplus = found_puzzles - known_puzzles
    missing = known_puzzles - found_puzzles
    overlap = found_puzzles & known_puzzles

    print(f"  Known puzzles:        {len(known_puzzles)}")
    print(f"  Found unique puzzles: {len(found_puzzles)}")
    print(f"  Overlap (match):      {len(overlap)}")
    print(f"  Surplus (found only): {len(surplus)}")
    print(f"  Missing (known only): {len(missing)}")

    if not surplus:
        print("\n  No surplus puzzles — results match the known set exactly.")
        return

    print(f"\n--- SURPLUS PUZZLES ({len(surplus)}) ---")
    surplus_list = sorted(surplus)
    for i, p in enumerate(surplus_list):
        print(f"\n  [{i+1}] Puzzle:   {p}")
        print(f"      Clues:    {get_clue_count(p)}")
        print(f"      Solution: {solutions.get(p, 'NOT FOUND')}")

    if missing:
        print(f"\n--- MISSING PUZZLES ({len(missing)}) ---")
        for i, p in enumerate(sorted(missing)[:10]):
            print(f"  [{i+1}] {p}")
        if len(missing) > 10:
            print(f"  ... and {len(missing) - 10} more")

    print(f"\n[5/5] Checking {len(surplus)} surplus puzzles via symmetry transformations...")
    print("      (3.3M transforms per puzzle — this will take a while)")

    known_by_pattern = defaultdict(list)
    for kp in known_puzzles:
        known_by_pattern[get_clue_pattern(kp)].append(kp)
    print(f"  Index built: {len(known_by_pattern)} unique clue patterns")

    matches_found = 0
    genuine_new = []

    for i, surplus_p in enumerate(surplus_list):
        print(f"\n  --- Surplus [{i+1}/{len(surplus_list)}]: {surplus_p} ---")
        matched_known, description = find_symmetry_match(surplus_p, known_by_pattern)
        if matched_known is not None:
            matches_found += 1
            print(f"  MATCH FOUND -> Known: {matched_known}")
            print(f"  Via: {description}")
        else:
            genuine_new.append(surplus_p)
            print(f"  NO MATCH — potentially genuinely new!")

    print("\n" + "=" * 70)
    print("  FINAL RESULTS")
    print("=" * 70)
    print(f"  Total surplus:                 {len(surplus)}")
    print(f"  Matched via symmetry:          {matches_found}")
    print(f"  Genuinely new puzzles:         {len(genuine_new)}")

    if genuine_new:
        print("\n  *** POTENTIALLY NEW 17-CLUE PUZZLES ***")
        for p in genuine_new:
            print(f"    {p}  (solution: {solutions.get(p, '?')})")
    else:
        print(f"\n  All {len(surplus)} surplus puzzles are symmetry-equivalent to known puzzles.")

    results_file = "surplus_analysis_results.txt"
    with open(results_file, 'w') as f:
        f.write("17-Clue Puzzle Surplus Analysis Results\n")
        f.write("=" * 50 + "\n\n")
        f.write(f"Known puzzles:       {len(known_puzzles)}\n")
        f.write(f"Found puzzles:       {len(found_puzzles)}\n")
        f.write(f"Overlap:             {len(overlap)}\n")
        f.write(f"Surplus:             {len(surplus)}\n")
        f.write(f"Missing:             {len(missing)}\n")
        f.write(f"Matched via symmetry:{matches_found}\n")
        f.write(f"Genuinely new:       {len(genuine_new)}\n\n")
        f.write("SURPLUS PUZZLES:\n")
        for i, p in enumerate(surplus_list):
            f.write(f"  [{i+1}] {p} -> {solutions.get(p, '?')}\n")
        f.write(f"\nMISSING PUZZLES ({len(missing)}):\n")
        for i, p in enumerate(sorted(missing)):
            f.write(f"  [{i+1}] {p}\n")

    print(f"\n  Results saved to: {results_file}")


if __name__ == "__main__":
    main()
