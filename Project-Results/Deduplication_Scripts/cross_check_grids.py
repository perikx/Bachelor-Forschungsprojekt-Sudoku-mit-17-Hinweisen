"""
Cross-check analysis:
  1) Read all 17_Clue_Solutions_Output.txt files -> extract the solution grid
     (the part AFTER the comma on each line). Group puzzles by solution grid.
  2) Read all Grids_time_*.txt files -> parse the "Puzzles found: N" from each
     progress line. This tells us how many 17-clue puzzles the searcher claimed
     to find for each grid it processed.
  3) Compare:
       - expected count from Grids_time logs (sum of "Puzzles found")
       - actual count from Solutions output (number of lines whose solution
         matches a given grid)
  4) Report mismatches and determine if the total of 49,173 unique puzzles
     exceeds the known 49,158 because of genuine new finds or just duplicates.
"""

import os
import re
from collections import defaultdict, Counter

WORKSPACE = r"c:\Users\Yussuf\Desktop\17-Clue-Search"
KNOWN_17_CLUE_COUNT = 49158

# ---------------------------------------------------------------------------
# 1.  Collect all puzzles + solutions
# ---------------------------------------------------------------------------

def find_files(root, filename):
    """Walk workspace and return all paths matching filename."""
    results = []
    for dirpath, _, filenames in os.walk(root):
        for f in filenames:
            if f == filename:
                results.append(os.path.join(dirpath, f))
    return results


def find_files_glob(root, pattern):
    """Walk workspace and return all paths matching a glob-like prefix."""
    results = []
    for dirpath, _, filenames in os.walk(root):
        for f in filenames:
            if re.match(pattern, f, re.IGNORECASE):
                results.append(os.path.join(dirpath, f))
    return results


def load_solutions(files):
    """
    Read all solution files.  Each line is: puzzle,solution
    Returns:
      all_entries: list of (puzzle, solution, filepath, line_num)
    """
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
    """
    Read all puzzle-only output files.
    Returns list of (puzzle, filepath, line_num)
    """
    entries = []
    for fp in files:
        with open(fp, "r", encoding="utf-8") as fh:
            for ln, line in enumerate(fh, 1):
                puzzle = line.strip()
                if len(puzzle) == 81 and puzzle.isdigit():
                    entries.append((puzzle, fp, ln))
    return entries


def load_grids_time(files):
    """
    Parse Grids_time_*.txt log files.
    Returns list of (puzzles_found, filepath, line_num) per progress line.
    Also returns the total expected count per file.
    """
    # pattern: [Progress] N/M | Grid Time: ...s Puzzles found: K
    prog_re = re.compile(
        r"\[Progress\]\s+\d+/\d+\s+\|.*Puzzles found:\s+(\d+)"
    )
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


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def main():
    # --- Find files ---
    solution_files = find_files(WORKSPACE, "17_Clue_Solutions_Output.txt")
    puzzle_files   = find_files(WORKSPACE, "17_Clue_Puzzles_Output.txt")
    grids_files    = find_files_glob(WORKSPACE, r"Grids_time_.*\.txt")

    print("=" * 90)
    print("FILES FOUND")
    print("=" * 90)
    print(f"\nSolution files ({len(solution_files)}):")
    for f in solution_files:
        print(f"  - {os.path.relpath(f, WORKSPACE)}")
    print(f"\nPuzzle files ({len(puzzle_files)}):")
    for f in puzzle_files:
        print(f"  - {os.path.relpath(f, WORKSPACE)}")
    print(f"\nGrids_time log files ({len(grids_files)}):")
    for f in grids_files:
        print(f"  - {os.path.relpath(f, WORKSPACE)}")

    # --- Load data ---
    print("\n" + "=" * 90)
    print("LOADING DATA...")
    print("=" * 90)

    solutions = load_solutions(solution_files)
    puzzles   = load_puzzles(puzzle_files)
    grid_entries, grid_totals = load_grids_time(grids_files)

    print(f"\nTotal puzzle+solution entries loaded: {len(solutions)}")
    print(f"Total puzzle-only entries loaded:     {len(puzzles)}")

    # --- Grids_time summary ---
    print("\n" + "=" * 90)
    print("GRIDS_TIME LOG SUMMARY (expected puzzle counts)")
    print("=" * 90)
    grand_expected = 0
    for fp, total in grid_totals.items():
        rel = os.path.relpath(fp, WORKSPACE)
        print(f"  {rel}: {total} puzzles expected")
        grand_expected += total
    print(f"  TOTAL expected from logs: {grand_expected}")

    # --- Actual counts from solution files ---
    print("\n" + "=" * 90)
    print("SOLUTION FILE SUMMARY (actual puzzle counts)")
    print("=" * 90)
    per_solution_file = Counter()
    for _, _, fp, _ in solutions:
        per_solution_file[fp] += 1
    grand_actual = 0
    for fp, count in per_solution_file.items():
        rel = os.path.relpath(fp, WORKSPACE)
        print(f"  {rel}: {count} puzzles")
        grand_actual += count
    print(f"  TOTAL actual from solution files: {grand_actual}")

    # --- Match expected vs actual per folder ---
    print("\n" + "=" * 90)
    print("EXPECTED vs ACTUAL PER FOLDER")
    print("=" * 90)
    # Group by parent folder
    def folder_key(path):
        return os.path.dirname(os.path.relpath(path, WORKSPACE))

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

    # --- Distribution: puzzles per solution grid ---
    print("\n" + "=" * 90)
    print("PUZZLE DISTRIBUTION BY SOLUTION GRID")
    print("=" * 90)

    # Group puzzles by their solution grid
    grid_to_puzzles = defaultdict(list)
    for puzzle, solution, fp, ln in solutions:
        grid_to_puzzles[solution].append((puzzle, fp, ln))

    puzzle_counts = Counter()
    for grid, plist in grid_to_puzzles.items():
        puzzle_counts[len(plist)] += 1

    print(f"\n  Total unique solution grids: {len(grid_to_puzzles)}")
    print(f"\n  Distribution (puzzles per grid -> number of grids):")
    for count in sorted(puzzle_counts.keys()):
        print(f"    {count} puzzle(s) per grid: {puzzle_counts[count]} grid(s)")

    # --- Uniqueness analysis ---
    print("\n" + "=" * 90)
    print("UNIQUENESS ANALYSIS")
    print("=" * 90)

    unique_puzzles_from_solutions = set()
    for puzzle, _, _, _ in solutions:
        unique_puzzles_from_solutions.add(puzzle)

    unique_puzzles_from_puzzle_files = set()
    for puzzle, _, _ in puzzles:
        unique_puzzles_from_puzzle_files.add(puzzle)

    # Check consistency between puzzle files and solution files
    only_in_solutions = unique_puzzles_from_solutions - unique_puzzles_from_puzzle_files
    only_in_puzzles   = unique_puzzles_from_puzzle_files - unique_puzzles_from_solutions

    print(f"\n  Unique puzzles from Solution files: {len(unique_puzzles_from_solutions)}")
    print(f"  Unique puzzles from Puzzle files:   {len(unique_puzzles_from_puzzle_files)}")
    print(f"  Puzzles only in Solution files:     {len(only_in_solutions)}")
    print(f"  Puzzles only in Puzzle files:       {len(only_in_puzzles)}")

    total_with_dupes_solutions = len(solutions)
    total_with_dupes_puzzles   = len(puzzles)
    dupes_in_solutions = total_with_dupes_solutions - len(unique_puzzles_from_solutions)
    dupes_in_puzzles   = total_with_dupes_puzzles   - len(unique_puzzles_from_puzzle_files)

    print(f"\n  Total entries in Solution files: {total_with_dupes_solutions}  (duplicates: {dupes_in_solutions})")
    print(f"  Total entries in Puzzle files:   {total_with_dupes_puzzles}  (duplicates: {dupes_in_puzzles})")

    # --- The big question ---
    print("\n" + "=" * 90)
    print("FINAL VERDICT: NEW PUZZLES vs KNOWN 49,158?")
    print("=" * 90)

    unique_count = len(unique_puzzles_from_puzzle_files)
    diff = unique_count - KNOWN_17_CLUE_COUNT

    print(f"\n  Known 17-clue puzzle count:    {KNOWN_17_CLUE_COUNT}")
    print(f"  Your unique puzzle count:      {unique_count}")
    print(f"  Difference:                    {diff:+d}")

    if diff > 0:
        print(f"\n  --> You have {diff} MORE unique puzzles than the known {KNOWN_17_CLUE_COUNT}.")
        print(f"      This could mean you found {diff} genuinely new 17-clue puzzles,")
        print(f"      OR there may be errors in your search (false positives).")
        print(f"      To confirm, cross-reference against the published list.")
    elif diff == 0:
        print(f"\n  --> Your count EXACTLY matches the known {KNOWN_17_CLUE_COUNT}. No new puzzles found.")
    else:
        print(f"\n  --> You have {abs(diff)} FEWER unique puzzles than expected.")
        print(f"      Your search may have missed some grids or had incomplete runs.")

    # --- Check if grids_time expected totals explain the duplicates ---
    print("\n" + "=" * 90)
    print("DUPLICATE SOURCE ANALYSIS")
    print("=" * 90)
    print(f"\n  Total lines across all Puzzle files:    {total_with_dupes_puzzles}")
    print(f"  Total expected from Grids_time logs:    {grand_expected}")
    print(f"  Difference (Puzzle files - Grids logs): {total_with_dupes_puzzles - grand_expected:+d}")

    if total_with_dupes_puzzles == grand_expected:
        print("\n  --> The number of puzzle lines matches the Grids_time expectations exactly.")
        print("      Duplicates are being generated by the searcher itself (same puzzle found")
        print("      in multiple grids or reported multiple times for the same grid).")
    else:
        print(f"\n  --> There is a discrepancy of {abs(total_with_dupes_puzzles - grand_expected)} entries.")
        print("      Some puzzle lines may not correspond to Grids_time progress entries.")

    print("\n" + "=" * 90)
    print("DONE")
    print("=" * 90)


if __name__ == "__main__":
    main()
