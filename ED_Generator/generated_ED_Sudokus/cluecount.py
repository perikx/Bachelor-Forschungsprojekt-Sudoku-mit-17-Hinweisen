import sys
from collections import Counter

def analyze_clue_counts(file_path):
    print(f"Scanning {file_path} for small hitting sets...")
    
    clue_counts = Counter()
    total_parsed = 0
    sets_below_17 = []

    try:
        # Open with fallback encoding handling (UTF-16 vs UTF-8)
        try:
            f = open(file_path, 'r', encoding='utf-16')
            lines = f.readlines()
        except UnicodeError:
            f = open(file_path, 'r', encoding='utf-8', errors='ignore')
            lines = f.readlines()
        finally:
            if 'f' in locals(): f.close()

        for line in lines:
            line = line.strip()
            if "Thread:" in line:
                parts = line.split('\t')
                if len(parts) >= 2:
                    puzzle = parts[1].strip()
                    
                    # Count Clues (Non-zero digits)
                    # We assume '.' or '0' are empty cells.
                    clue_count = 0
                    for char in puzzle:
                        if char in '123456789':
                            clue_count += 1
                    
                    clue_counts[clue_count] += 1
                    total_parsed += 1

                    if clue_count < 17:
                        sets_below_17.append((parts[0], puzzle, clue_count))

    except Exception as e:
        print(f"Error reading file: {e}")
        return

    print(f"\n=== ANALYSIS REPORT ===")
    print(f"Total Hitting Sets Scanned: {total_parsed}")
    print("\n--- Clue Count Distribution ---")
    
    # Sort by number of clues
    for count in sorted(clue_counts.keys()):
        amount = clue_counts[count]
        zeros = 81 - count
        print(f"{count} Clues ({zeros} zeros): {amount} found")

    print("\n--- 'Less than 17' Check ---")
    if len(sets_below_17) > 0:
        print(f"🚨 FOUND {len(sets_below_17)} SETS WITH LESS THAN 17 CLUES!")
        for item in sets_below_17:
            print(f"  [{item[0]}] Clues: {item[2]} | Puzzle: {item[1]}")
    else:
        print("✅ No sets found with less than 17 clues.")

if __name__ == "__main__":
    analyze_clue_counts("Hitting_Sets.txt")