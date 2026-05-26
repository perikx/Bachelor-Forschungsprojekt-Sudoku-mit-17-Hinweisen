"""Quick analysis: what relabeling convention does the known list use?"""

with open("17_Clue_Puzzles.txt", 'r') as f:
    lines = [l.strip() for l in f if len(l.strip()) >= 81]

print("First 10 known puzzles — checking digit order:")
for line in lines[:10]:
    p = line[:81]
    # Extract digits in order of appearance
    seen = []
    for c in p:
        if c != '.' and c not in seen:
            seen.append(c)
    print(f"  {p[:40]}...  first-seen: {''.join(seen)}")

print("\nLast 10 known puzzles:")
for line in lines[-10:]:
    p = line[:81]
    seen = []
    for c in p:
        if c != '.' and c not in seen:
            seen.append(c)
    print(f"  {p[:40]}...  first-seen: {''.join(seen)}")

# Check if all known puzzles have first-seen digits in order 1,2,3,...
non_canonical = 0
for line in lines:
    p = line[:81]
    seen = []
    for c in p:
        if c != '.' and c not in seen:
            seen.append(c)
    expected = [str(i) for i in range(1, len(seen)+1)]
    if seen != expected:
        non_canonical += 1
        if non_canonical <= 5:
            print(f"\n  NON-CANONICAL: {p}")
            print(f"    First-seen: {''.join(seen)}  Expected: {''.join(expected)}")

print(f"\nTotal non-canonical (first-seen != 1,2,...): {non_canonical} / {len(lines)}")
