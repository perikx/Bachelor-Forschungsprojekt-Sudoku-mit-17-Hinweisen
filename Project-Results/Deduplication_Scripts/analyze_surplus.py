"""
analyze_surplus.py — Identify and analyze the 15 surplus 17-clue puzzles
=========================================================================
This script:
  1. Loads the known 49,158 puzzles from the published list
  2. Loads all unique puzzles from the user's search results (3 folders)
  3. Identifies the surplus puzzles (in user's results but not in known list)
  4. Identifies any missing puzzles (in known list but not in user's results)
  5. For each surplus puzzle, applies all Sudoku symmetry transformations
     to check whether it's actually equivalent to a known puzzle

Sudoku symmetries:
  - 3! = 6 band (row-triple) permutations
  - (3!)^3 = 216 row-within-band permutations
  - 3! = 6 stack (column-triple) permutations
  - (3!)^3 = 216 column-within-stack permutations
  - 9! relabelings (handled via canonical first-seen mapping)
  - 2 transpose states (original + transposed)
  Total structural: 2 × 6 × 216 × 6 × 216 = 3,359,232

Usage:
  python analyze_surplus.py
"""

import os
import sys
import itertools
from collections import defaultdict

# ============================================================
# PATHS
# ============================================================

KNOWN_PUZZLES_FILE = r"17_Clue_Puzzles.txt"

USER_PUZZLE_FILES = [
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\Endergebnis - Kopie\17_Clue_Puzzles_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\alghero\17_Clue_Search\17_Clue_Puzzles_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\Nekton\17_Clue_Puzzles_Output.txt",
]

USER_SOLUTION_FILES = [
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\Endergebnis - Kopie\17_Clue_Solutions_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\alghero\17_Clue_Search\17_Clue_Solutions_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\Nekton\17_Clue_Solutions_Output.txt",
]

# ============================================================
# HELPERS
# ============================================================

def normalize_puzzle(p):
    """Normalize puzzle string: replace '.' with '0', strip whitespace."""
    return p.strip().replace('.', '0')

def load_known_puzzles(filepath):
    """Load the known 49,158 puzzles, normalized to use '0' for empty cells."""
    puzzles = set()
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                puzzles.add(normalize_puzzle(line[:81]))
    return puzzles

def load_user_puzzles(filepaths):
    """Load all user puzzles, return unique set and total count."""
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

def load_user_solutions(filepaths):
    """Load puzzle -> solution mapping from solution files."""
    puzzle_to_solution = {}
    for fp in filepaths:
        with open(fp, 'r') as f:
            for line in f:
                line = line.strip()
                if ',' in line:
                    parts = line.split(',')
                    if len(parts) >= 2 and len(parts[0]) >= 81 and len(parts[1]) >= 81:
                        puzzle = parts[0][:81]
                        solution = parts[1][:81]
                        puzzle_to_solution[puzzle] = solution
    return puzzle_to_solution

# ============================================================
# SYMMETRY TRANSFORMATIONS
# ============================================================

PERMS3 = list(itertools.permutations([0, 1, 2]))  # 6 permutations of {0,1,2}

def transpose_grid(grid):
    """Transpose a 9x9 grid (list of 81 ints)."""
    out = [0] * 81
    for r in range(9):
        for c in range(9):
            out[c * 9 + r] = grid[r * 9 + c]
    return out

def apply_transformation(grid, band_perm, row_perms, stack_perm, col_perms):
    """
    Apply a structural transformation to a 9x9 grid.
    
    band_perm: tuple of 3 ints — which source band goes to each destination
    row_perms: tuple of 3 tuples — row permutation within each destination band
    stack_perm: tuple of 3 ints — which source stack goes to each destination
    col_perms: tuple of 3 tuples — col permutation within each destination stack
    
    Returns: transformed grid as list of 81 ints (NOT relabeled yet)
    """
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
    """
    Relabel a grid so that digits appear in first-seen order: 1,2,3,...
    Returns: relabeled grid as tuple of 81 ints
    """
    mapping = {}
    next_label = 1
    out = [0] * 81
    for i in range(81):
        val = grid[i]
        if val == 0:
            out[i] = 0
        else:
            if val not in mapping:
                mapping[val] = next_label
                next_label += 1
            out[i] = mapping[val]
    return tuple(out)

def grid_to_string(grid):
    """Convert a grid (list/tuple of ints) to an 81-char string."""
    return ''.join(str(d) for d in grid)

def string_to_grid(s):
    """Convert an 81-char string to a list of ints."""
    return [int(c) for c in s]

def compute_minlex_puzzle(puzzle_str):
    """
    Compute the MinLex canonical form of a 17-clue puzzle.
    Applies all 3,359,232 structural symmetries + relabeling.
    Returns the minimum lexicographic puzzle string.
    """
    grid = string_to_grid(puzzle_str)
    min_form = tuple(grid)  # start with identity as candidate
    
    # We need to relabel the identity too for fair comparison
    min_form = relabel_grid(grid)
    
    grids_to_check = [grid, transpose_grid(grid)]
    
    for src in grids_to_check:
        for band_perm in PERMS3:
            for rp0 in PERMS3:
                for rp1 in PERMS3:
                    for rp2 in PERMS3:
                        for stack_perm in PERMS3:
                            for cp0 in PERMS3:
                                for cp1 in PERMS3:
                                    for cp2 in PERMS3:
                                        transformed = apply_transformation(
                                            src, band_perm, (rp0, rp1, rp2),
                                            stack_perm, (cp0, cp1, cp2)
                                        )
                                        relabeled = relabel_grid(transformed)
                                        if relabeled < min_form:
                                            min_form = relabeled
    
    return grid_to_string(min_form)

def compute_all_equivalent_puzzles_fast(puzzle_str):
    """
    Generate ALL equivalent forms of a puzzle under Sudoku symmetries.
    Returns a set of normalized puzzle strings.
    
    This is used to check if a surplus puzzle matches any known puzzle
    under symmetry. We generate all forms and check intersection.
    """
    grid = string_to_grid(puzzle_str)
    equivalents = set()
    
    grids_to_check = [grid, transpose_grid(grid)]
    
    for src in grids_to_check:
        for band_perm in PERMS3:
            for rp0 in PERMS3:
                for rp1 in PERMS3:
                    for rp2 in PERMS3:
                        for stack_perm in PERMS3:
                            for cp0 in PERMS3:
                                for cp1 in PERMS3:
                                    for cp2 in PERMS3:
                                        transformed = apply_transformation(
                                            src, band_perm, (rp0, rp1, rp2),
                                            stack_perm, (cp0, cp1, cp2)
                                        )
                                        # Apply all 9! digit relabelings? No — too many.
                                        # Instead, relabel to canonical and store that
                                        relabeled = relabel_grid(transformed)
                                        equivalents.add(grid_to_string(relabeled))
    
    return equivalents

def check_surplus_against_known_via_minlex(surplus_puzzles, known_puzzles):
    """
    For each surplus puzzle, compute its MinLex form, and also compute MinLex 
    of all known puzzles. Check if any surplus puzzle's MinLex matches a known 
    puzzle's MinLex.
    
    More efficient approach: 
    - Compute MinLex of each surplus puzzle
    - Compute MinLex of each known puzzle  
    But computing MinLex of 49,158 known puzzles would take forever.
    
    Better approach:
    - For each surplus puzzle, generate ALL its equivalent forms under symmetry
    - Check if any equivalent form matches a known puzzle directly
    """
    results = {}
    
    for i, surplus in enumerate(surplus_puzzles):
        print(f"\n  Checking surplus puzzle {i+1}/{len(surplus_puzzles)}: {surplus}")
        
        # Quick check: try all digit relabelings of the surplus puzzle
        # against the known set (much faster than full symmetry)
        found_match = None
        
        # Generate all equivalent forms
        print(f"    Generating all symmetry-equivalent forms...")
        equivalents = compute_all_equivalent_puzzles_fast(surplus)
        print(f"    Generated {len(equivalents)} equivalent forms")
        
        # Now for each equivalent, try all possible digit relabelings
        # Actually, the relabeling is already canonical (first-seen).
        # But the known puzzles use a different labeling.
        # We need to check if any relabeling of any structural transform matches.
        
        # Strategy: For each structural transform of the surplus puzzle,
        # try all 9! relabelings... that's way too many (362880 × 3.3M)
        
        # Better strategy: For each structural transform, the clue pattern
        # (which cells are filled) is fixed. We can match by clue pattern.
        
        # Even better: Normalize both to the SAME canonical form.
        # Compute MinLex of surplus and MinLex of each known puzzle.
        # But that's O(49158 × 3.3M) which is way too slow.
        
        # PRACTICAL approach: Generate all structural transforms of the surplus,
        # then for each, try all possible relabelings that map the known puzzle's
        # digits to our digits. Since we have only 17 clues, and typically ~8-9
        # distinct digits, this constrains the relabeling heavily.
        
        # Actually the SIMPLEST correct approach for 15 puzzles:
        # For each surplus puzzle, generate all transforms (3.3M structural)
        # For each transform, normalize it (relabel first-seen -> 1,2,...) 
        # Then check if any normalized known puzzle has the same clue PATTERN
        # and the same normalized form.
        
        # But wait — we can't just relabel to first-seen because the known puzzles
        # have their own labeling. We need to try all digit-mappings.
        
        # CORRECT approach: Two puzzles are equivalent iff there exists a symmetry
        # transform T such that T(puzzle1) = puzzle2 (after relabeling).
        # This means: for structural transform T, if T(surplus) and known_puzzle
        # have the same clue pattern, and there's a digit permutation mapping
        # T(surplus) to known_puzzle, they're equivalent.
        
        # For each structural transform of surplus:
        #   - Get the clue pattern (set of filled positions)
        #   - For each known puzzle with the same clue pattern:
        #     - Check if there's a digit permutation mapping one to the other
        
        # Let's build an index of known puzzles by clue pattern
        pass
    
    return results


def get_clue_pattern(puzzle_str):
    """Return frozenset of indices where puzzle has a clue (non-zero)."""
    return frozenset(i for i in range(81) if puzzle_str[i] != '0')

def get_clue_count(puzzle_str):
    """Count number of clues in a puzzle."""
    return sum(1 for c in puzzle_str if c != '0' and c != '.')

def check_digit_permutation_match(puzzle_a, puzzle_b):
    """
    Check if there exists a digit permutation (relabeling) that maps puzzle_a to puzzle_b.
    Both must have the same clue pattern. Returns the mapping if found, None otherwise.
    """
    mapping = {}
    reverse_mapping = {}
    
    for i in range(81):
        a_val = puzzle_a[i]
        b_val = puzzle_b[i]
        
        if a_val == '0' and b_val == '0':
            continue
        if a_val == '0' or b_val == '0':
            return None  # different clue patterns
        
        if a_val in mapping:
            if mapping[a_val] != b_val:
                return None  # inconsistent mapping
        else:
            if b_val in reverse_mapping:
                if reverse_mapping[b_val] != a_val:
                    return None  # two different digits map to same target
            mapping[a_val] = b_val
            reverse_mapping[b_val] = a_val
    
    return mapping

def find_symmetry_match(surplus_puzzle, known_by_pattern):
    """
    Check if surplus_puzzle is equivalent to any known puzzle under Sudoku symmetries.
    
    Returns: (matched_known_puzzle, transformation_description) or (None, None)
    """
    grid = string_to_grid(surplus_puzzle)
    
    phases = [
        ("original", grid),
        ("transposed", transpose_grid(grid)),
    ]
    
    for phase_name, src in phases:
        for bp_idx, band_perm in enumerate(PERMS3):
            for sp_idx, stack_perm in enumerate(PERMS3):
                for rp0_idx, rp0 in enumerate(PERMS3):
                    for rp1_idx, rp1 in enumerate(PERMS3):
                        for rp2_idx, rp2 in enumerate(PERMS3):
                            for cp0_idx, cp0 in enumerate(PERMS3):
                                for cp1_idx, cp1 in enumerate(PERMS3):
                                    for cp2_idx, cp2 in enumerate(PERMS3):
                                        transformed = apply_transformation(
                                            src, band_perm, (rp0, rp1, rp2),
                                            stack_perm, (cp0, cp1, cp2)
                                        )
                                        t_str = grid_to_string(transformed)
                                        pattern = get_clue_pattern(t_str)
                                        
                                        # Check against known puzzles with same clue pattern
                                        if pattern in known_by_pattern:
                                            for known in known_by_pattern[pattern]:
                                                mapping = check_digit_permutation_match(t_str, known)
                                                if mapping is not None:
                                                    desc = (f"{phase_name}, "
                                                           f"bands={band_perm}, "
                                                           f"rows=({rp0},{rp1},{rp2}), "
                                                           f"stacks={stack_perm}, "
                                                           f"cols=({cp0},{cp1},{cp2}), "
                                                           f"relabel={mapping}")
                                                    return known, desc
    
    return None, None


# ============================================================
# MAIN
# ============================================================

def main():
    print("=" * 70)
    print("  17-Clue Puzzle Surplus Analysis")
    print("=" * 70)
    
    # Step 1: Load known puzzles
    print("\n[1/5] Loading known 49,158 puzzles...")
    known_puzzles = load_known_puzzles(KNOWN_PUZZLES_FILE)
    print(f"  Loaded {len(known_puzzles)} unique known puzzles")
    
    # Step 2: Load user puzzles
    print("\n[2/5] Loading user's search results...")
    user_puzzles, user_total = load_user_puzzles(USER_PUZZLE_FILES)
    print(f"  Total lines: {user_total}")
    print(f"  Unique puzzles: {len(user_puzzles)}")
    print(f"  Duplicates removed: {user_total - len(user_puzzles)}")
    
    # Step 3: Load solutions (for context on surplus puzzles)
    print("\n[3/5] Loading solution mappings...")
    solutions = load_user_solutions(USER_SOLUTION_FILES)
    print(f"  Loaded {len(solutions)} puzzle->solution mappings")
    
    # Step 4: Compare
    print("\n[4/5] Comparing puzzle sets...")
    
    surplus = user_puzzles - known_puzzles
    missing = known_puzzles - user_puzzles
    overlap = user_puzzles & known_puzzles
    
    print(f"  Known puzzles:       {len(known_puzzles)}")
    print(f"  User unique puzzles: {len(user_puzzles)}")
    print(f"  Overlap (match):     {len(overlap)}")
    print(f"  Surplus (user only): {len(surplus)}")
    print(f"  Missing (known only):{len(missing)}")
    
    if not surplus:
        print("\n  ✓ No surplus puzzles! Your results match the known set exactly.")
        return
    
    # Print surplus puzzles details
    print(f"\n--- SURPLUS PUZZLES ({len(surplus)}) ---")
    surplus_list = sorted(surplus)
    for i, p in enumerate(surplus_list):
        clue_count = get_clue_count(p)
        sol = solutions.get(p, "NOT FOUND")
        print(f"\n  [{i+1}] Puzzle:   {p}")
        print(f"      Clues:    {clue_count}")
        print(f"      Solution: {sol}")
    
    if missing:
        print(f"\n--- MISSING PUZZLES ({len(missing)}) ---")
        missing_list = sorted(missing)
        for i, p in enumerate(missing_list[:10]):  # show first 10
            print(f"  [{i+1}] {p}")
        if len(missing) > 10:
            print(f"  ... and {len(missing) - 10} more")
    
    # Step 5: Check surplus puzzles against known via symmetry transforms
    print(f"\n[5/5] Checking {len(surplus)} surplus puzzles against known puzzles")
    print("      via Sudoku symmetry transformations...")
    print("      (This will take a while — 3.3M transforms per puzzle × 49K known)")
    
    # Build index of known puzzles by clue pattern for fast lookup
    print("\n  Building clue-pattern index of known puzzles...")
    known_by_pattern = defaultdict(list)
    for kp in known_puzzles:
        pattern = get_clue_pattern(kp)
        known_by_pattern[pattern].append(kp)
    print(f"  Index built: {len(known_by_pattern)} unique clue patterns")
    
    # Check each surplus puzzle
    matches_found = 0
    genuine_new = []
    
    for i, surplus_p in enumerate(surplus_list):
        print(f"\n  --- Surplus puzzle [{i+1}/{len(surplus_list)}] ---")
        print(f"  Puzzle: {surplus_p}")
        
        matched_known, description = find_symmetry_match(surplus_p, known_by_pattern)
        
        if matched_known is not None:
            matches_found += 1
            print(f"  ✓ MATCH FOUND — this is equivalent to a known puzzle!")
            print(f"    Known:  {matched_known}")
            print(f"    Via:    {description}")
        else:
            genuine_new.append(surplus_p)
            print(f"  ✗ NO MATCH — this puzzle appears to be genuinely new!")
    
    # Final summary
    print("\n" + "=" * 70)
    print("  FINAL RESULTS")
    print("=" * 70)
    print(f"  Total surplus puzzles:              {len(surplus)}")
    print(f"  Matched via symmetry (duplicates):  {matches_found}")
    print(f"  Genuinely new puzzles:              {len(genuine_new)}")
    
    if genuine_new:
        print("\n  *** POTENTIALLY NEW 17-CLUE PUZZLES ***")
        for p in genuine_new:
            sol = solutions.get(p, "?")
            print(f"    {p}  (solution: {sol})")
    else:
        print(f"\n  ✓ All {len(surplus)} surplus puzzles are symmetry-equivalent")
        print(f"    to known puzzles. Your search correctly found 49,158 unique puzzles.")
        print(f"    The surplus was caused by the search finding equivalent")
        print(f"    puzzles that differ by Sudoku symmetry transformations")
        print(f"    (row/column/band/stack permutations, relabeling, or transposition).")
    
    # Save results
    results_file = "surplus_analysis_results.txt"
    with open(results_file, 'w') as f:
        f.write("17-Clue Puzzle Surplus Analysis Results\n")
        f.write("=" * 50 + "\n\n")
        f.write(f"Known puzzles:       {len(known_puzzles)}\n")
        f.write(f"User unique puzzles: {len(user_puzzles)}\n")
        f.write(f"Overlap:             {len(overlap)}\n")
        f.write(f"Surplus:             {len(surplus)}\n")
        f.write(f"Missing:             {len(missing)}\n")
        f.write(f"Matched via symmetry:{matches_found}\n")
        f.write(f"Genuinely new:       {len(genuine_new)}\n\n")
        
        f.write("SURPLUS PUZZLES:\n")
        for i, p in enumerate(surplus_list):
            sol = solutions.get(p, "?")
            f.write(f"  [{i+1}] {p} -> {sol}\n")
        
        f.write(f"\nMISSING PUZZLES ({len(missing)}):\n")
        for i, p in enumerate(sorted(missing)):
            f.write(f"  [{i+1}] {p}\n")
    
    print(f"\n  Results saved to: {results_file}")


if __name__ == "__main__":
    main()
