"""
Merges all puzzle output files and removes exact-string duplicates.
"""
import os

PUZZLE_FILES = [
    os.path.join(os.path.dirname(__file__), "..", "Raw_Search_Output",
                 "Run_1_Nekton_23k", "17_Clue_Puzzles_Output.txt"),
    os.path.join(os.path.dirname(__file__), "..", "Raw_Search_Output",
                 "Run_2_Alghero_Nekton", "alghero", "17_Clue_Search", "17_Clue_Puzzles_Output.txt"),
    os.path.join(os.path.dirname(__file__), "..", "Raw_Search_Output",
                 "Run_2_Alghero_Nekton", "Nekton", "17_Clue_Puzzles_Output.txt"),
]

OUTPUT = os.path.join(os.path.dirname(__file__), "..", "Canonicalization", "our_puzzles_merged.txt")

seen = set()
total = 0
dupes = 0

with open(OUTPUT, 'w') as out:
    for fp in PUZZLE_FILES:
        with open(fp, 'r') as f:
            for line in f:
                line = line.strip()
                if len(line) >= 81:
                    puzzle = line[:81]
                    total += 1
                    if puzzle not in seen:
                        seen.add(puzzle)
                        out.write(puzzle + '\n')
                    else:
                        dupes += 1

print(f"Total lines read:   {total}")
print(f"Duplicates removed: {dupes}")
print(f"Unique puzzles:     {len(seen)}")
print(f"Written to:         {OUTPUT}")
