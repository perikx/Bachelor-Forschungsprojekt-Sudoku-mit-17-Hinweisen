"""
extract_unique.py
Extracts the exactly 49,158 unique 17-clue puzzles found by the user,
removing the 15 symmetry duplicates.
"""

import sys

def main():
    raw_file = "user_puzzles_merged.txt"
    minlex_file = "user_puzzles_minlex_v2.txt"
    
    unique_raw_output = "Unique_17_Clue_Puzzles_Found_Raw.txt"
    unique_minlex_output = "Unique_17_Clue_Puzzles_Found_MinLex.txt"
    
    seen_minlex = set()
    unique_raws = []
    unique_minlexes = []
    
    with open(raw_file, "r") as r_f, open(minlex_file, "r") as m_f:
        for raw_line, minlex_line in zip(r_f, m_f):
            raw_p = raw_line.strip()
            minlex_p = minlex_line.strip()
            
            if len(raw_p) >= 81 and len(minlex_p) >= 81:
                raw_p = raw_p[:81]
                minlex_p = minlex_p[:81]
                
                if minlex_p not in seen_minlex:
                    seen_minlex.add(minlex_p)
                    unique_raws.append(raw_p)
                    unique_minlexes.append(minlex_p)

    with open(unique_raw_output, "w") as out:
        for p in sorted(unique_raws):
            out.write(p + "\n")
            
    with open(unique_minlex_output, "w") as out:
        for p in sorted(unique_minlexes):
            out.write(p + "\n")
            
    print(f"Extracted {len(unique_raws)} unique raw puzzles to {unique_raw_output}")
    print(f"Extracted {len(unique_minlexes)} unique MinLex puzzles to {unique_minlex_output}")

if __name__ == "__main__":
    main()
