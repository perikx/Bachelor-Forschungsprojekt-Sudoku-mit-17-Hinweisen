"""
compare_minlex.py — Compare MinLex-canonicalized user puzzles against known list
================================================================================
Both sets should now be in the same canonical form (MinLex, '.' for empty).
"""

def load_puzzles(filepath):
    """Load puzzles from file, one per line, stripped."""
    puzzles = set()
    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                puzzles.add(line[:81])
    return puzzles


def main():
    print("=" * 70)
    print("  MinLex Comparison: User Puzzles vs Known 49,158")
    print("=" * 70)

    # Load known puzzles (already MinLex, uses '.' for empty)
    known = load_puzzles("known_puzzles_our_minlex.txt")
    print(f"\nKnown MinLex puzzles loaded:  {len(known)}")

    # Load user puzzles (now MinLex-canonicalized, uses '.' for empty)
    user_minlex = load_puzzles("user_puzzles_minlex_v2.txt")
    print(f"User MinLex puzzles loaded:   {len(user_minlex)}")

    # Also load the raw -> minlex mapping for traceability
    raw_puzzles = []
    with open("user_puzzles_merged.txt", 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                raw_puzzles.append(line[:81])

    minlex_puzzles = []
    with open("user_puzzles_minlex_v2.txt", 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                minlex_puzzles.append(line[:81])

    # Build raw -> minlex mapping
    raw_to_ml = {}
    ml_to_raws = {}
    for raw, ml in zip(raw_puzzles, minlex_puzzles):
        raw_to_ml[raw] = ml
        if ml not in ml_to_raws:
            ml_to_raws[ml] = []
        ml_to_raws[ml].append(raw)

    # How many raw puzzles collapsed to the same MinLex form?
    print(f"\nUnique raw puzzles:            {len(raw_puzzles)}")
    print(f"Unique MinLex forms:           {len(user_minlex)}")
    collapsed = len(raw_puzzles) - len(user_minlex)
    print(f"Collapsed (symmetry dupes):    {collapsed}")

    collisions = {ml: raws for ml, raws in ml_to_raws.items() if len(raws) > 1}
    print(f"MinLex forms with >1 raw src:  {len(collisions)}")

    # Compare sets
    overlap = user_minlex & known
    surplus = user_minlex - known
    missing = known - user_minlex

    print(f"\n--- Comparison Results ---")
    print(f"Overlap (exact match):  {len(overlap)}")
    print(f"Surplus (user only):    {len(surplus)}")
    print(f"Missing (known only):   {len(missing)}")

    # Verdict
    print(f"\n{'=' * 70}")
    if len(surplus) == 0 and len(missing) == 0:
        print("  PERFECT MATCH!")
        print(f"  Your {len(raw_puzzles)} raw puzzles (after removing 34 exact duplicates)")
        print(f"  map to exactly {len(user_minlex)} unique MinLex puzzles,")
        print(f"  matching the known 49,158 exactly.")
        print(f"")
        print(f"  The original surplus of {collapsed} was caused by your search finding")
        print(f"  symmetry-equivalent versions of the same puzzle from different")
        print(f"  input grids. These collapse to the same MinLex form.")
    elif len(surplus) == 0:
        print(f"  NO SURPLUS -- but {len(missing)} known puzzles are MISSING from your search.")
    elif len(missing) == 0:
        print(f"  ALL known puzzles found, plus {len(surplus)} POTENTIALLY NEW puzzles!")
    else:
        print(f"  MIXED: {len(surplus)} surplus, {len(missing)} missing")
    print(f"{'=' * 70}")

    # Show surplus details
    if surplus:
        print(f"\n--- SURPLUS PUZZLES ({len(surplus)}) ---")
        for i, sp in enumerate(sorted(surplus)):
            raws = ml_to_raws.get(sp, ["?"])
            print(f"\n  [{i+1}] MinLex: {sp}")
            for r in raws:
                print(f"       Raw:    {r}")

    # Show missing details
    if missing:
        print(f"\n--- MISSING PUZZLES (first 20 of {len(missing)}) ---")
        for i, mp in enumerate(sorted(missing)[:20]):
            print(f"  [{i+1}] {mp}")
        if len(missing) > 20:
            print(f"  ... and {len(missing) - 20} more")

    # Show symmetry collisions
    if collisions:
        print(f"\n--- SYMMETRY COLLISIONS ({len(collisions)} groups) ---")
        print(f"These are raw puzzles that map to the same MinLex form:")
        for i, (ml, raws) in enumerate(sorted(collisions.items())):
            if i >= 30:
                print(f"\n  ... and {len(collisions) - 30} more collision groups")
                break
            print(f"\n  MinLex: {ml}")
            for r in raws:
                print(f"    Raw:  {r}")

    # Save results
    results_file = "comparison_results.txt"
    with open(results_file, 'w') as f:
        f.write("MinLex Comparison Results\n")
        f.write("=" * 50 + "\n\n")
        f.write(f"Known:    {len(known)}\n")
        f.write(f"User ML:  {len(user_minlex)}\n")
        f.write(f"Overlap:  {len(overlap)}\n")
        f.write(f"Surplus:  {len(surplus)}\n")
        f.write(f"Missing:  {len(missing)}\n")
        f.write(f"Collapsed:{collapsed}\n\n")

        if surplus:
            f.write("SURPLUS:\n")
            for sp in sorted(surplus):
                f.write(f"  {sp}\n")
                for r in ml_to_raws.get(sp, []):
                    f.write(f"    raw: {r}\n")
            f.write("\n")

        if missing:
            f.write(f"MISSING ({len(missing)}):\n")
            for mp in sorted(missing):
                f.write(f"  {mp}\n")
            f.write("\n")

        f.write(f"COLLISIONS ({len(collisions)}):\n")
        for ml, raws in sorted(collisions.items()):
            f.write(f"  {ml}\n")
            for r in raws:
                f.write(f"    {r}\n")

    print(f"\nFull results saved to: {results_file}")


if __name__ == "__main__":
    main()
