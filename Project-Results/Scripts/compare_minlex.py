"""
compare_minlex.py — Compare MinLex-canonicalized found puzzles against known list
================================================================================
Both sets should be in the same canonical form (MinLex, '.' for empty).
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
    print("  MinLex Comparison: Found Puzzles vs Known 49,158")
    print("=" * 70)

    known = load_puzzles("known_puzzles_our_minlex.txt")
    print(f"\nKnown MinLex puzzles loaded:  {len(known)}")

    found_minlex = load_puzzles("our_puzzles_minlex_v2.txt")
    print(f"Found MinLex puzzles loaded:  {len(found_minlex)}")

    raw_puzzles = []
    with open("our_puzzles_merged.txt", 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                raw_puzzles.append(line[:81])

    minlex_puzzles = []
    with open("our_puzzles_minlex_v2.txt", 'r') as f:
        for line in f:
            line = line.strip()
            if len(line) >= 81:
                minlex_puzzles.append(line[:81])
    raw_to_ml = {}
    ml_to_raws = {}
    for raw, ml in zip(raw_puzzles, minlex_puzzles):
        raw_to_ml[raw] = ml
        if ml not in ml_to_raws:
            ml_to_raws[ml] = []
        ml_to_raws[ml].append(raw)

    print(f"\nUnique raw puzzles:            {len(raw_puzzles)}")
    print(f"Unique MinLex forms:           {len(found_minlex)}")
    collapsed = len(raw_puzzles) - len(found_minlex)
    print(f"Collapsed (symmetry dupes):    {collapsed}")

    collisions = {ml: raws for ml, raws in ml_to_raws.items() if len(raws) > 1}
    print(f"MinLex forms with >1 raw src:  {len(collisions)}")

    overlap = found_minlex & known
    surplus = found_minlex - known
    missing = known - found_minlex

    print(f"\n--- Comparison Results ---")
    print(f"Overlap (exact match):  {len(overlap)}")
    print(f"Surplus (found only):   {len(surplus)}")
    print(f"Missing (known only):   {len(missing)}")

    print(f"\n{'=' * 70}")
    if len(surplus) == 0 and len(missing) == 0:
        print("  PERFECT MATCH!")
        print(f"  {len(raw_puzzles)} raw puzzles map to exactly {len(found_minlex)} unique MinLex puzzles,")
        print(f"  matching the known 49,158 exactly.")
        print(f"  The {collapsed} collapsed pairs were symmetry-equivalent puzzles from different input grids.")
    elif len(surplus) == 0:
        print(f"  NO SURPLUS -- but {len(missing)} known puzzles are MISSING.")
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

    if collisions:
        print(f"\n--- SYMMETRY COLLISIONS ({len(collisions)} groups) ---")
        for i, (ml, raws) in enumerate(sorted(collisions.items())):
            if i >= 30:
                print(f"\n  ... and {len(collisions) - 30} more collision groups")
                break
            print(f"\n  MinLex: {ml}")
            for r in raws:
                print(f"    Raw:  {r}")

    results_file = "comparison_results.txt"
    with open(results_file, 'w') as f:
        f.write("MinLex Comparison Results\n")
        f.write("=" * 50 + "\n\n")
        f.write(f"Known:    {len(known)}\n")
        f.write(f"Found ML: {len(found_minlex)}\n")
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
