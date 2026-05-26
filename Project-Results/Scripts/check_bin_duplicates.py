"""
Checks all .bin input files for duplicate grids (within and across files).
"""

import os
from collections import defaultdict

SEARCH_ROOT = os.path.join(os.path.dirname(__file__), "..", "Raw_Search_Output")


def unpack_grid(chunk):
    grid = []
    for i in range(40):
        byte = chunk[i]
        grid.append((byte >> 4) & 0x0F)
        grid.append(byte & 0x0F)
    grid.append((chunk[40] >> 4) & 0x0F)
    return grid


def grid_to_string(grid):
    return "".join(str(d) for d in grid)


def find_bin_files(root):
    paths = []
    for dirpath, _, filenames in os.walk(root):
        for fname in filenames:
            if fname.lower().endswith(".bin"):
                paths.append(os.path.join(dirpath, fname))
    return sorted(paths)


def read_grids_from_bin(filepath):
    grids = []
    with open(filepath, "rb") as f:
        idx = 0
        while True:
            chunk = f.read(41)
            if not chunk or len(chunk) < 41:
                break
            idx += 1
            grids.append((grid_to_string(unpack_grid(chunk)), idx))
    return grids


def main():
    bin_files = find_bin_files(SEARCH_ROOT)
    if not bin_files:
        print("No .bin files found!")
        return

    print("=" * 90)
    print("BIN FILE DUPLICATE CHECK")
    print("=" * 90)
    print(f"\nFound {len(bin_files)} .bin file(s):\n")
    for f in bin_files:
        rel = os.path.relpath(f, SEARCH_ROOT)
        size = os.path.getsize(f)
        print(f"  - {rel}  ({size:,} bytes, ~{size // 41:,} grids)")

    grid_locations = defaultdict(list)
    file_counts = {}

    print("\nReading grids...")
    for filepath in bin_files:
        rel = os.path.relpath(filepath, SEARCH_ROOT)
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

    duplicates = {g: locs for g, locs in grid_locations.items() if len(locs) > 1}

    within_file_dupes = {}
    cross_file_dupes = {}
    for grid, locs in duplicates.items():
        if len({fp for fp, _ in locs}) == 1:
            within_file_dupes[grid] = locs
        else:
            cross_file_dupes[grid] = locs

    print(f"\n  Grids appearing more than once: {len(duplicates)}")
    print(f"    - Within same file:           {len(within_file_dupes)}")
    print(f"    - Across different files:      {len(cross_file_dupes)}")

    if cross_file_dupes:
        print("\n" + "=" * 90)
        print("CROSS-FILE DUPLICATES")
        print("=" * 90)
        for i, (grid, locs) in enumerate(cross_file_dupes.items(), 1):
            print(f"\n#{i}  Grid: {grid}")
            for filepath, idx in locs:
                print(f"       -> File: {os.path.relpath(filepath, SEARCH_ROOT)}  |  Index: {idx}")
            if i >= 50:
                remaining = len(cross_file_dupes) - 50
                if remaining > 0:
                    print(f"\n  ... and {remaining} more cross-file duplicates")
                break
    else:
        print("\n  No cross-file duplicates found.")

    if within_file_dupes:
        print("\n" + "=" * 90)
        print("WITHIN-FILE DUPLICATES")
        print("=" * 90)
        for i, (grid, locs) in enumerate(within_file_dupes.items(), 1):
            print(f"\n#{i}  Grid: {grid}")
            for filepath, idx in locs:
                print(f"       -> File: {os.path.relpath(filepath, SEARCH_ROOT)}  |  Index: {idx}")
            if i >= 50:
                remaining = len(within_file_dupes) - 50
                if remaining > 0:
                    print(f"\n  ... and {remaining} more within-file duplicates")
                break
    else:
        print("\n  No within-file duplicates found.")

    print("\n" + "=" * 90)
    print("DONE")
    print("=" * 90)


if __name__ == "__main__":
    main()
