"""
Scans all '17_Clue_Puzzles_Output.txt' files across the workspace,
finds duplicate puzzle strings, and reports each duplicate's file path
and 1-based line index.
"""

import os
from collections import defaultdict

WORKSPACE = r"c:\Users\Yussuf\Desktop\17-Clue-Search"
TARGET_FILENAME = "17_Clue_Puzzles_Output.txt"


def find_target_files(root: str) -> list[str]:
    """Walk the workspace and collect all matching file paths."""
    paths = []
    for dirpath, _, filenames in os.walk(root):
        for fname in filenames:
            if fname == TARGET_FILENAME:
                paths.append(os.path.join(dirpath, fname))
    return paths


def main():
    files = find_target_files(WORKSPACE)
    if not files:
        print("No files named '{}' found.".format(TARGET_FILENAME))
        return

    print(f"Found {len(files)} file(s):\n")
    for f in files:
        print(f"  - {f}")
    print()

    # Map each puzzle string → list of (file, line_number) occurrences
    puzzle_locations: dict[str, list[tuple[str, int]]] = defaultdict(list)
    total_lines = 0

    for filepath in files:
        with open(filepath, "r", encoding="utf-8") as fh:
            for line_num, line in enumerate(fh, start=1):
                puzzle = line.strip()
                if puzzle:  # skip blank lines
                    puzzle_locations[puzzle].append((filepath, line_num))
                    total_lines += 1

    # Filter to only duplicates (appear more than once)
    duplicates = {
        puzzle: locs
        for puzzle, locs in puzzle_locations.items()
        if len(locs) > 1
    }

    print(f"Total puzzles read: {total_lines}")
    print(f"Unique puzzles:     {len(puzzle_locations)}")
    print(f"Duplicate puzzles:  {len(duplicates)}\n")

    if not duplicates:
        print("No duplicates found!")
        return

    print("=" * 90)
    print("DUPLICATE DETAILS")
    print("=" * 90)

    for i, (puzzle, locs) in enumerate(duplicates.items(), start=1):
        print(f"\n#{i}  Puzzle: {puzzle}")
        print(f"     Appears {len(locs)} time(s):")
        for filepath, line_num in locs:
            # Show a shorter relative path for readability
            rel = os.path.relpath(filepath, WORKSPACE)
            print(f"       -> File: {rel}  |  Line: {line_num}")

    print("\n" + "=" * 90)
    print(f"Summary: {len(duplicates)} puzzle(s) appear more than once.")
    print("=" * 90)


if __name__ == "__main__":
    main()
