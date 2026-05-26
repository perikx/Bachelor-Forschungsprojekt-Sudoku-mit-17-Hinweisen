"""
debug_minlex.py — Debug the MinLex discrepancy by testing specific puzzles
==========================================================================
Take a known puzzle and a surplus puzzle, run both through our Python MinLex,
and see if the Python and C++ implementations agree.
"""

import itertools

PERMS3 = list(itertools.permutations(range(3)))

def transpose(grid):
    out = [0]*81
    for r in range(9):
        for c in range(9):
            out[c*9+r] = grid[r*9+c]
    return out

def apply_transform(grid, bp, rps, sp, cps):
    out = [0]*81
    for bd in range(3):
        bs = bp[bd]
        rp = rps[bs]  # SOURCE band indexing
        for rib in range(3):
            sr = bs*3 + rp[rib]
            for sd in range(3):
                ss = sp[sd]
                cp = cps[ss]  # SOURCE stack indexing
                for cis in range(3):
                    sc = ss*3 + cp[cis]
                    di = (bd*3+rib)*9 + sd*3 + cis
                    out[di] = grid[sr*9+sc]
    return out

def relabel(grid):
    mapping = {}
    nxt = 1
    out = []
    for v in grid:
        if v == 0:
            out.append(0)
        else:
            if v not in mapping:
                mapping[v] = nxt
                nxt += 1
            out.append(mapping[v])
    return tuple(out)

def minlex(puzzle_str):
    grid = [int(c) if c != '.' else 0 for c in puzzle_str]
    min_form = relabel(grid)
    
    trans = transpose(grid)
    for src in (grid, trans):
        for bp in PERMS3:
            for sp in PERMS3:
                for rp0 in PERMS3:
                    for rp1 in PERMS3:
                        for rp2 in PERMS3:
                            for cp0 in PERMS3:
                                for cp1 in PERMS3:
                                    for cp2 in PERMS3:
                                        t = apply_transform(src, bp, (rp0,rp1,rp2), sp, (cp0,cp1,cp2))
                                        r = relabel(t)
                                        if r < min_form:
                                            min_form = r
    return ''.join('.' if d==0 else str(d) for d in min_form)

# Load one surplus and find its raw puzzle
with open("comparison_results.txt", 'r') as f:
    content = f.read()

# Extract first surplus puzzle
import re
surplus_match = re.search(r'SURPLUS:\n\s+(\S+)', content)
if surplus_match:
    first_surplus = surplus_match.group(1)
    print(f"First surplus MinLex (from C++ tool): {first_surplus}")
else:
    print("Could not find surplus puzzle")
    exit()

# Find the raw puzzle that maps to this surplus
raw_match = re.search(r'SURPLUS:\n\s+\S+\n\s+raw: (\S+)', content)
if raw_match:
    raw_puzzle = raw_match.group(1)
    print(f"Raw puzzle:                            {raw_puzzle}")
else:
    print("Could not find raw puzzle")
    exit()

# Now compute MinLex in Python
print("\nComputing MinLex in Python (this takes ~30 sec)...")
py_minlex = minlex(raw_puzzle)
print(f"Python MinLex:                         {py_minlex}")
print(f"C++ MinLex:                            {first_surplus}")
print(f"Match: {py_minlex == first_surplus}")

# Also check: is the Python MinLex in the known set?
known = set()
with open("17_Clue_Puzzles.txt", 'r') as f:
    for line in f:
        line = line.strip()
        if len(line) >= 81:
            known.add(line[:81])

print(f"\nPython MinLex in known set: {py_minlex in known}")
print(f"C++ MinLex in known set:   {first_surplus in known}")

# Check the first few known puzzles that are "missing" 
print("\n\n--- Checking first missing puzzle ---")
missing_match = re.search(r'MISSING \(\d+\):\n\s+(\S+)', content)
if missing_match:
    first_missing = missing_match.group(1)
    print(f"First missing known puzzle: {first_missing}")
    print(f"In known set: {first_missing in known}")
    
    # Compute its MinLex
    print("Computing Python MinLex of missing puzzle...")
    py_ml_missing = minlex(first_missing)
    print(f"Python MinLex of missing: {py_ml_missing}")
    print(f"Same as input:            {py_ml_missing == first_missing}")
