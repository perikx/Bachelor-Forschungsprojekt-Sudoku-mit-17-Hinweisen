"""
investigate_discrepancy.py — Investigate the 1505 MinLex mismatches
===================================================================
Are the surplus and missing puzzles equivalent under a different
canonicalization convention? Check by comparing clue PATTERNS.
"""

def load_puzzles_list(filepath):
    puzzles = []
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                puzzles.append(line[:81])
    return puzzles

def load_puzzles_set(filepath):
    return set(load_puzzles_list(filepath))

def get_clue_pattern(puzzle):
    """Return tuple of indices where puzzle has a clue."""
    return tuple(i for i in range(81) if puzzle[i] != '.' and puzzle[i] != '0')

def get_clue_values(puzzle):
    """Return the clue values at clue positions."""
    return tuple(puzzle[i] for i in range(81) if puzzle[i] != '.' and puzzle[i] != '0')

def normalize_empty(puzzle):
    """Normalize: replace '.' with '0' for comparison."""
    return puzzle.replace('.', '0')

def main():
    print("=" * 70)
    print("  Investigating 1505 MinLex Mismatches")
    print("=" * 70)

    known = load_puzzles_set("17_Clue_Puzzles.txt")
    found_ml = load_puzzles_set("our_puzzles_minlex.txt")

    raw_list = load_puzzles_list("our_puzzles_merged.txt")
    ml_list = load_puzzles_list("our_puzzles_minlex.txt")
    raw_to_ml = dict(zip(raw_list, ml_list))

    surplus = sorted(found_ml - known)
    missing = sorted(known - found_ml)

    print(f"\nSurplus: {len(surplus)}")
    print(f"Missing: {len(missing)}")

    surplus_norm = {normalize_empty(p) for p in surplus}
    missing_norm = {normalize_empty(p) for p in missing}
    norm_overlap = surplus_norm & missing_norm
    print(f"  Surplus normalized: {len(surplus_norm)}")
    print(f"  Missing normalized: {len(missing_norm)}")
    print(f"  Overlap after normalizing empty cells: {len(norm_overlap)}")

    # Hypothesis 2: Check if surplus puzzles' clue patterns match missing puzzles
    print("\n--- Check 2: Clue pattern matching ---")
    surplus_patterns = {}
    for p in surplus:
        pat = get_clue_pattern(p)
        if pat not in surplus_patterns:
            surplus_patterns[pat] = []
        surplus_patterns[pat].append(p)

    missing_patterns = {}
    for p in missing:
        pat = get_clue_pattern(p)
        if pat not in missing_patterns:
            missing_patterns[pat] = []
        missing_patterns[pat].append(p)

    common_patterns = set(surplus_patterns.keys()) & set(missing_patterns.keys())
    print(f"  Unique clue patterns in surplus: {len(surplus_patterns)}")
    print(f"  Unique clue patterns in missing: {len(missing_patterns)}")
    print(f"  Common clue patterns: {len(common_patterns)}")

    # For common patterns, check if the clues just differ by digit relabeling
    relabel_matches = 0
    for pat in list(common_patterns)[:20]:
        sp = surplus_patterns[pat]
        mp = missing_patterns[pat]
        # For each pair, check if there's a digit permutation mapping
        for s in sp:
            for m in mp:
                # Build mapping from surplus digit -> missing digit
                mapping = {}
                reverse = {}
                valid = True
                for i in range(81):
                    sv = s[i]
                    mv = m[i]
                    if sv == '.' and mv == '.':
                        continue
                    if (sv == '.') != (mv == '.'):
                        valid = False
                        break
                    if sv in mapping:
                        if mapping[sv] != mv:
                            valid = False
                            break
                    else:
                        if mv in reverse and reverse[mv] != sv:
                            valid = False
                            break
                        mapping[sv] = mv
                        reverse[mv] = sv
                if valid:
                    relabel_matches += 1
    print(f"  Relabel matches found (first 20 patterns): {relabel_matches}")

    print("\n--- Sample comparisons ---")
    for i in range(min(5, len(surplus))):
        sp = surplus[i]
        print(f"\n  Surplus [{i+1}]: {sp}")
        # Find closest missing puzzle by pattern
        sp_pat = get_clue_pattern(sp)
        if sp_pat in missing_patterns:
            for mp in missing_patterns[sp_pat]:
                print(f"  Missing:     {mp}")
                # Show digit mapping
                mapping = {}
                for j in range(81):
                    if sp[j] != '.' and sp[j] != '0':
                        mapping[sp[j]] = mp[j]
                print(f"  Digit map:   {mapping}")
        else:
            print(f"  No matching pattern in missing set")

    print("\n--- Check 3: Relabeling convention ---")
    print("  Our tool relabels digits in first-seen order (left to right, top to bottom)")
    print("  The known list may use a different convention.")
    print("\n  Checking all surplus/missing pairs for relabeling matches...")
    total_relabel_matches = 0
    matched_surplus = set()
    matched_missing = set()
    
    for pat in common_patterns:
        for s in surplus_patterns[pat]:
            for m in missing_patterns[pat]:
                if m in matched_missing:
                    continue
                mapping = {}
                reverse = {}
                valid = True
                for j in range(81):
                    sv = s[j]
                    mv = m[j]
                    if (sv in '.0') and (mv in '.0'):
                        continue
                    if (sv in '.0') != (mv in '.0'):
                        valid = False
                        break
                    if sv in mapping:
                        if mapping[sv] != mv:
                            valid = False
                            break
                    else:
                        if mv in reverse and reverse[mv] != sv:
                            valid = False
                            break
                        mapping[sv] = mv
                        reverse[mv] = sv
                if valid:
                    total_relabel_matches += 1
                    matched_surplus.add(s)
                    matched_missing.add(m)
                    break  # move to next surplus puzzle
    
    print(f"  Total relabel matches: {total_relabel_matches}")
    print(f"  Surplus puzzles matched: {len(matched_surplus)}")
    print(f"  Missing puzzles matched: {len(matched_missing)}")
    print(f"  Unmatched surplus: {len(surplus) - len(matched_surplus)}")
    print(f"  Unmatched missing: {len(missing) - len(matched_missing)}")

    if total_relabel_matches == len(surplus):
        print(f"\n  ** ALL mismatches explained by different digit relabeling. **")
        print(f"  Puzzles are correct, just in a different canonical form than the known list.")


if __name__ == "__main__":
    main()
