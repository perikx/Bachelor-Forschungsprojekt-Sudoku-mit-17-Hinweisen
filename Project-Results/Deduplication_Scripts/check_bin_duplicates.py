"""
Reads all .bin files in the workspace using the unpack_grid function from
read_sudoku.py, converts each grid to a string, and checks for duplicates
both within and across files.
"""

import os
from collections import defaultdict

# --- Reuse unpack_grid from read_sudoku.py ---
def unpack_grid(chunk):
    """
    Entpackt 41 Bytes Binaerdaten in eine Liste von 81 Integers.
    Format:
      - Bytes 0-39: Je 2 Zahlen (High Nibble, Low Nibble)
      - Byte 40: Letzte Zahl im High Nibble
    """
    grid = []
    for i in range(40):
        byte = chunk[i]
        num1 = (byte >> 4) & 0x0F
        grid.append(num1)
        num2 = byte & 0x0F
        grid.append(num2)
    last_byte = chunk[40]
    last_num = (last_byte >> 4) & 0x0F
    grid.append(last_num)
    return grid


def grid_to_string(grid):
    """Convert list of 81 ints to an 81-char string."""
    return "".join(str(d) for d in grid)


def find_bin_files(root):
    """Walk workspace and collect all .bin file paths."""
    paths = []
    for dirpath, _, filenames in os.walk(root):
        for fname in filenames:
            if fname.lower().endswith(".bin"):
                paths.append(os.path.join(dirpath, fname))
    return sorted(paths)


def read_grids_from_bin(filepath):
    """
    Read all 41-byte grid chunks from a .bin file.
    Returns list of (grid_string, 1-based_index).
    """
    grids = []
    file_size = os.path.getsize(filepath)
    with open(filepath, "rb") as f:
        idx = 0
        while True:
            chunk = f.read(41)
            if not chunk:
                break
            if len(chunk) < 41:
                break
            idx += 1
            grid = unpack_grid(chunk)
            grids.append((grid_to_string(grid), idx))
    return grids


WORKSPACE = r"c:\Users\Yussuf\Desktop\17-Clue-Search"


def main():
    bin_files = find_bin_files(WORKSPACE)
    if not bin_files:
        print("No .bin files found!")
        return

    print("=" * 90)
    print("BIN FILE DUPLICATE CHECK")
    print("=" * 90)
    print(f"\nFound {len(bin_files)} .bin file(s):\n")
    for f in bin_files:
        rel = os.path.relpath(f, WORKSPACE)
        size = os.path.getsize(f)
        expected_grids = size // 41
        print(f"  - {rel}  ({size:,} bytes, ~{expected_grids:,} grids)")

    # --- Read all grids ---
    # Map: grid_string -> list of (filepath, index)
    grid_locations = defaultdict(list)
    file_counts = {}

    print("\nReading grids...")
    for filepath in bin_files:
        rel = os.path.relpath(filepath, WORKSPACE)
        grids = read_grids_from_bin(filepath)
        file_counts[filepath] = len(grids)
        print(f"  {rel}: {len(grids):,} grids loaded")
        for grid_str, idx in grids:
            grid_locations[grid_str].append((filepath, idx))

    total_grids = sum(file_counts.values())
    unique_grids = len(grid_locations)

    print(f"\n  Total grids read:  {total_grids:,}")
    print(f"  Unique grids:      {unique_grids:,}")
    print(f"  Duplicate grids:   {total_grids - unique_grids:,}")

    # --- Find duplicates ---
    duplicates = {
        grid: locs for grid, locs in grid_locations.items()
        if len(locs) > 1
    }

    # Categorize: within-file vs cross-file
    within_file_dupes = {}
    cross_file_dupes = {}
    for grid, locs in duplicates.items():
        files_involved = set(fp for fp, _ in locs)
        if len(files_involved) == 1:
            within_file_dupes[grid] = locs
        else:
            cross_file_dupes[grid] = locs

    print(f"\n  Grids appearing more than once: {len(duplicates)}")
    print(f"    - Within same file:           {len(within_file_dupes)}")
    print(f"    - Across different files:      {len(cross_file_dupes)}")

    # --- Report cross-file duplicates (most interesting) ---
    if cross_file_dupes:
        print("\n" + "=" * 90)
        print("CROSS-FILE DUPLICATES (same grid in multiple .bin files)")
        print("=" * 90)
        for i, (grid, locs) in enumerate(cross_file_dupes.items(), 1):
            print(f"\n#{i}  Grid: {grid}")
            print(f"     Appears {len(locs)} time(s):")
            for filepath, idx in locs:
                rel = os.path.relpath(filepath, WORKSPACE)
                print(f"       -> File: {rel}  |  Index: {idx}")
            if i >= 50:  # cap output
                remaining = len(cross_file_dupes) - 50
                if remaining > 0:
                    print(f"\n  ... and {remaining} more cross-file duplicates")
                break
    else:
        print("\n  No cross-file duplicates found.")

    # --- Report within-file duplicates ---
    if within_file_dupes:
        print("\n" + "=" * 90)
        print("WITHIN-FILE DUPLICATES (same grid repeated in one .bin file)")
        print("=" * 90)
        for i, (grid, locs) in enumerate(within_file_dupes.items(), 1):
            print(f"\n#{i}  Grid: {grid}")
            print(f"     Appears {len(locs)} time(s):")
            for filepath, idx in locs:
                rel = os.path.relpath(filepath, WORKSPACE)
                print(f"       -> File: {rel}  |  Index: {idx}")
            if i >= 50:
                remaining = len(within_file_dupes) - 50
                if remaining > 0:
                    print(f"\n  ... and {remaining} more within-file duplicates")
                break
    else:
        print("\n  No within-file duplicates found.")

    # --- Impact analysis ---
    print("\n" + "=" * 90)
    print("IMPACT ON SEARCH RESULTS")
    print("=" * 90)

    # Count how many extra grid searches were done due to duplicate inputs
    extra_searches = total_grids - unique_grids
    print(f"\n  You searched {total_grids:,} grids total across all .bin files.")
    print(f"  Of those, {unique_grids:,} are unique input grids.")
    if extra_searches > 0:
        print(f"  --> {extra_searches:,} grid(s) were searched MORE THAN ONCE (duplicate input).")
        print(f"      This means some of your 'found' puzzles could be counted multiple times")
        print(f"      because the same grid was fed to the searcher more than once.")

        # How many puzzles came from duplicate grids?
        # We can't know exactly without mapping grid->solution, but we can flag
        # the number of affected grids
        total_extra_puzzle_slots = 0
        for grid, locs in duplicates.items():
            total_extra_puzzle_slots += len(locs) - 1  # extra occurrences
        print(f"      Total extra grid occurrences: {total_extra_puzzle_slots}")
    else:
        print(f"  --> No duplicate input grids. Every grid was searched exactly once.")

    print("\n" + "=" * 90)
    print("DONE")
    print("=" * 90)


if __name__ == "__main__":
    main()
