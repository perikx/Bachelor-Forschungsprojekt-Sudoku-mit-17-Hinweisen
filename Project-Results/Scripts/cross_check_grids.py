"""
Cross-check analysis:
  1) Read all 17_Clue_Solutions_Output.txt files, group puzzles by solution grid.
  2) Parse Grids_time_*.txt logs for per-grid puzzle counts.
  3) Compare expected vs actual counts per folder.
  4) Report uniqueness and compare against the known 49,158.
"""

import os
import re
from collections import defaultdict, Counter

SEARCH_ROOT = os.path.join(os.path.dirname(__file__), "..", "Raw_Search_Output")
KNOWN_17_CLUE_COUNT = 49158


def find_files(root, filename):
    results = []
    for dirpath, _, filenames in os.walk(root):
        for f in filenames:
            if f == filename:
                results.append(os.path.join(dirpath, f))
    return results


def find_files_glob(root, pattern):
    results = []
    for dirpath, _, filenames in os.walk(root):
        for f in filenames:
            if re.match(pattern, f, re.IGNORECASE):
                results.append(os.path.join(dirpath, f))
    return results


def load_solutions(files):
    entries = []
    for fp in files:
        with open(fp, "r", encoding="utf-8") as fh:
            for ln, line in enumerate(fh, 1):
                line = line.strip()
                if "," not in line:
                    continue
                puzzle, solution = line.split(",", 1)
                if len(puzzle) == 81 and len(solution) == 81:
                    entries.append((puzzle, solution, fp, ln))
    return entries


def load_puzzles(files):
    entries = []
    for fp in files:
        with open(fp, "r", encoding="utf-8") as fh:
            for ln, line in enumerate(fh, 1):
                puzzle = line.strip()
                if len(puzzle) == 81 and puzzle.isdigit():
                    entries.append((puzzle, fp, ln))
    return entries


def load_grids_time(files):
    prog_re = re.compile(r"\[Progress\]\s+\d+/\d+\s+\|.*Puzzles found:\s+(\d+)")
    per_file = {}
    all_entries = []
    for fp in files:
        total = 0
        with open(fp, "r", encoding="utf-8") as fh:
            for ln, line in enumerate(fh, 1):
                m = prog_re.search(line)
                if m:
                    count = int(m.group(1))
                    total += count
                    all_entries.append((count, fp, ln))
        per_file[fp] = total
    return all_entries, per_file


def main():
    solution_files = find_files(SEARCH_ROOT, "17_Clue_Solutions_Output.txt")
    puzzle_files   = find_files(SEARCH_ROOT, "17_Clue_Puzzles_Output.txt")
    grids_files    = find_files_glob(SEARCH_ROOT, r"Grids_time_.*\.txt")

    print("=" * 90)
    print("FILES FOUND")
    print("=" * 90)
    print(f"\nSolution files ({len(solution_files)}):")
    for f in solution_files:
        print(f"  - {os.path.relpath(f, SEARCH_ROOT)}")
    print(f"\nPuzzle files ({len(puzzle_files)}):")
    for f in puzzle_files:
        print(f"  - {os.path.relpath(f, SEARCH_ROOT)}")
    print(f"\nGrids_time log files ({len(grids_files)}):")
    for f in grids_files:
        print(f"  - {os.path.relpath(f, SEARCH_ROOT)}")

    print("\n" + "=" * 90)
    print("LOADING DATA...")
    print("=" * 90)

    solutions = load_solutions(solution_files)
    puzzles   = load_puzzles(puzzle_files)
    grid_entries, grid_totals = load_grids_time(grids_files)

    print(f"\nTotal puzzle+solution entries loaded: {len(solutions)}")
    print(f"Total puzzle-only entries loaded:     {len(puzzles)}")

    print("\n" + "=" * 90)
    print("GRIDS_TIME LOG SUMMARY (expected puzzle counts)")
    print("=" * 90)
    grand_expected = 0
    for fp, total in grid_totals.items():
        print(f"  {os.path.relpath(fp, SEARCH_ROOT)}: {total} puzzles expected")
        grand_expected += total
    print(f"  TOTAL expected from logs: {grand_expected}")

    print("\n" + "=" * 90)
    print("SOLUTION FILE SUMMARY (actual puzzle counts)")
    print("=" * 90)
    per_solution_file = Counter()
    for _, _, fp, _ in solutions:
        per_solution_file[fp] += 1
    grand_actual = 0
    for fp, count in per_solution_file.items():
        print(f"  {os.path.relpath(fp, SEARCH_ROOT)}: {count} puzzles")
        grand_actual += count
    print(f"  TOTAL actual from solution files: {grand_actual}")

    print("\n" + "=" * 90)
    print("EXPECTED vs ACTUAL PER FOLDER")
    print("=" * 90)

    def folder_key(path):
        return os.path.dirname(os.path.relpath(path, SEARCH_ROOT))

    expected_by_folder = defaultdict(int)
    for fp, total in grid_totals.items():
        expected_by_folder[folder_key(fp)] += total

    actual_by_folder = defaultdict(int)
    for _, _, fp, _ in solutions:
        actual_by_folder[folder_key(fp)] += 1

    all_folders = sorted(set(list(expected_by_folder.keys()) + list(actual_by_folder.keys())))
    any_mismatch = False
    for folder in all_folders:
        exp = expected_by_folder.get(folder, 0)
        act = actual_by_folder.get(folder, 0)
        status = "OK" if exp == act else "MISMATCH"
        if exp != act:
            any_mismatch = True
        print(f"  {folder}:")
        print(f"    Expected (from Grids_time): {exp}")
        print(f"    Actual   (from Solutions):  {act}")
        print(f"    Status: {status}  (diff: {act - exp:+d})")
        print()

    if not any_mismatch:
        print("  All folders match expected vs actual counts.")

    print("\n" + "=" * 90)
    print("PUZZLE DISTRIBUTION BY SOLUTION GRID")
    print("=" * 90)

    grid_to_puzzles = defaultdict(list)
    for puzzle, solution, fp, ln in solutions:
        grid_to_puzzles[solution].append((puzzle, fp, ln))

    puzzle_counts = Counter(len(v) for v in grid_to_puzzles.values())

    print(f"\n  Total unique solution grids: {len(grid_to_puzzles)}")
    print(f"\n  Distribution (puzzles per grid -> number of grids):")
    for count in sorted(puzzle_counts.keys()):
        print(f"    {count} puzzle(s) per grid: {puzzle_counts[count]} grid(s)")

    print("\n" + "=" * 90)
    print("UNIQUENESS ANALYSIS")
    print("=" * 90)

    unique_from_solutions = set(p for p, _, _, _ in solutions)
    unique_from_puzzles   = set(p for p, _, _ in puzzles)

    only_in_solutions = unique_from_solutions - unique_from_puzzles
    only_in_puzzles   = unique_from_puzzles - unique_from_solutions

    print(f"\n  Unique puzzles from Solution files: {len(unique_from_solutions)}")
    print(f"  Unique puzzles from Puzzle files:   {len(unique_from_puzzles)}")
    print(f"  Puzzles only in Solution files:     {len(only_in_solutions)}")
    print(f"  Puzzles only in Puzzle files:       {len(only_in_puzzles)}")

    total_with_dupes_solutions = len(solutions)
    total_with_dupes_puzzles   = len(puzzles)
    print(f"\n  Total entries in Solution files: {total_with_dupes_solutions}  "
          f"(duplicates: {total_with_dupes_solutions - len(unique_from_solutions)})")
    print(f"  Total entries in Puzzle files:   {total_with_dupes_puzzles}  "
          f"(duplicates: {total_with_dupes_puzzles - len(unique_from_puzzles)})")

    print("\n" + "=" * 90)
    print("FINAL VERDICT: vs KNOWN 49,158")
    print("=" * 90)

    unique_count = len(unique_from_puzzles)
    diff = unique_count - KNOWN_17_CLUE_COUNT

    print(f"\n  Known 17-clue puzzle count: {KNOWN_17_CLUE_COUNT}")
    print(f"  Found unique puzzle count:  {unique_count}")
    print(f"  Difference:                 {diff:+d}")

    if diff > 0:
        print(f"\n  --> {diff} more unique puzzles than the known {KNOWN_17_CLUE_COUNT}.")
    elif diff == 0:
        print(f"\n  --> Exact match: {KNOWN_17_CLUE_COUNT}.")
    else:
        print(f"\n  --> {abs(diff)} fewer unique puzzles than expected.")

    print("\n" + "=" * 90)
    print("DONE")
    print("=" * 90)


if __name__ == "__main__":
    main()
