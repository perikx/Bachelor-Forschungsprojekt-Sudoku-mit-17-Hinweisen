"""
merge_and_dedup.py — Merge all user puzzle files and remove exact duplicates
"""
import sys

files = [
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\Endergebnis - Kopie\17_Clue_Puzzles_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\alghero\17_Clue_Search\17_Clue_Puzzles_Output.txt",
    r"C:\Users\Yussuf\Desktop\17-Clue-Search_Results\2_Suche\Nekton\17_Clue_Puzzles_Output.txt",
]

output = "user_puzzles_merged.txt"

seen = set()
total = 0
dupes = 0

with open(output, 'w') as out:
    for fp in files:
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
print(f"Written to:         {output}")
