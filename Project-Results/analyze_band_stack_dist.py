"""
Analyse: Aus welchen Bändern und Stacks bestehen die 17-Clue Sudokus?

Fast approach: Instead of building the full 2.6M raw_to_id map, we only
compute getCanonical for the ~295K band/stack extractions from 49158 grids.
Uses a cache to avoid recomputing identical bands.
"""

import re, sys
from collections import defaultdict
from itertools import permutations

BANDS_FILE = r"17_Clue_Search\data\First_Bands_string.txt"
SOLUTIONS_FILE = r"17_Clue_Search\data\17_Clue_Puzzles_solutions_minlex.txt"
GLOBAL_DIST_FILE = r"Project-Results\data\Band_dist.txt"
OUTPUT_FILE = r"Project-Results\data\17_Clue_Band_Stack_Analysis.txt"

PERMS3 = list(permutations(range(3)))

# ─── 1. Parse the 416 canonical bands ────────────────────────────────────────
def parse_canonical_bands(path):
    bands = []
    current = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            m = re.findall(r'\|\s*(\d)\s+(\d)\s+(\d)\s*', line)
            if m:
                for triple in m:
                    current.extend(int(x) for x in triple)
            if len(current) == 27:
                bands.append(tuple(current))
                current = []
    return bands

def relabel(band_27):
    """Relabel so first-seen symbols map to 1,2,...,9."""
    mapping = {}
    nxt = 1
    out = []
    for v in band_27:
        if v not in mapping:
            mapping[v] = nxt
            nxt += 1
        out.append(mapping[v])
    return tuple(out)

def get_canonical(band_27):
    """Smallest relabeled form under row/stack/column permutations."""
    min_b = relabel(band_27)
    b = band_27
    for p_row in PERMS3:
        for p_stack in PERMS3:
            for pc1 in PERMS3:
                for pc2 in PERMS3:
                    for pc3 in PERMS3:
                        pcs = [pc1, pc2, pc3]
                        out = [0]*27
                        for ri in range(3):
                            sr = p_row[ri]
                            for s in range(3):
                                ss = p_stack[s]
                                pc = pcs[ss]
                                base_src = sr*9 + ss*3
                                base_dst = ri*9 + s*3
                                out[base_dst]   = b[base_src + pc[0]]
                                out[base_dst+1] = b[base_src + pc[1]]
                                out[base_dst+2] = b[base_src + pc[2]]
                        c = relabel(tuple(out))
                        if c < min_b:
                            min_b = c
    return min_b

print("Parsing canonical bands...")
canonical_bands = parse_canonical_bands(BANDS_FILE)
assert len(canonical_bands) == 416, f"Expected 416 bands, got {len(canonical_bands)}"
canon_to_id = {}
for i, b in enumerate(canonical_bands):
    canon_to_id[b] = i

# Verify that canonical bands are self-canonical
print("Verifying canonical bands...")
for i, b in enumerate(canonical_bands):
    c = get_canonical(b)
    assert c == b, f"Band {i} is not self-canonical!"
print("  All 416 bands verified.")

# ─── 2. Cached canonical lookup ──────────────────────────────────────────────
_cache = {}
def lookup_band_id(band_27):
    """Relabel, compute canonical, look up ID. Cached."""
    rl = relabel(band_27)
    if rl in _cache:
        return _cache[rl]
    canon = get_canonical(band_27)
    cid = canon_to_id.get(canon, -1)
    _cache[rl] = cid
    return cid

# ─── 3. Extract band/stack from 81-int grid ──────────────────────────────────
def extract_band(grid81, band_idx):
    start = band_idx * 27
    return tuple(grid81[start:start+27])

def extract_stack(grid81, stack_idx):
    col_start = stack_idx * 3
    out = [0]*27
    for r in range(9):
        out[r]      = grid81[r*9 + col_start]
        out[9 + r]  = grid81[r*9 + col_start + 1]
        out[18 + r] = grid81[r*9 + col_start + 2]
    return tuple(out)

# ─── 4. Read grids ───────────────────────────────────────────────────────────
print("Reading 17-clue solution grids...")
with open(SOLUTIONS_FILE, encoding="utf-8") as f:
    grids = [line.strip() for line in f if len(line.strip()) == 81]
print(f"  {len(grids)} grids loaded.")

# ─── 5. First pass: collect all unique bands/stacks ──────────────────────────
print("Extracting unique bands and stacks...")
unique_bands = set()
grid_data = []  # list of (band0, band1, band2, stack0, stack1, stack2) as tuples

for gs in grids:
    g = [int(c) for c in gs]
    bs = []
    for bi in range(3):
        b = extract_band(g, bi)
        rl = relabel(b)
        unique_bands.add((b, rl))
        bs.append(b)
    ss = []
    for si in range(3):
        s = extract_stack(g, si)
        rl = relabel(s)
        unique_bands.add((s, rl))
        ss.append(s)
    grid_data.append((bs[0], bs[1], bs[2], ss[0], ss[1], ss[2]))

# Deduplicate by relabeled form
unique_relabeled = {}
for (raw, rl) in unique_bands:
    if rl not in unique_relabeled:
        unique_relabeled[rl] = raw

print(f"  Unique relabeled band/stack forms: {len(unique_relabeled)}")

# ─── 6. Compute canonical for each unique form ──────────────────────────────
print("Computing canonical forms (cached)...")
done = 0
for rl, raw in unique_relabeled.items():
    if rl not in _cache:
        canon = get_canonical(raw)
        cid = canon_to_id.get(canon, -1)
        _cache[rl] = cid
    done += 1
    if done % 500 == 0:
        print(f"  {done}/{len(unique_relabeled)}...")
print(f"  Done. {len(_cache)} entries cached.")

# ─── 7. Count distributions ─────────────────────────────────────────────────
print("Counting distributions...")
band_counts = [defaultdict(int) for _ in range(3)]
stack_counts = [defaultdict(int) for _ in range(3)]
all_band_counts = defaultdict(int)
all_stack_counts = defaultdict(int)
combined_counts = defaultdict(int)

for (b0, b1, b2, s0, s1, s2) in grid_data:
    for bi, b in enumerate([b0, b1, b2]):
        bid = lookup_band_id(b)
        band_counts[bi][bid] += 1
        all_band_counts[bid] += 1
        combined_counts[bid] += 1
    for si, s in enumerate([s0, s1, s2]):
        sid = lookup_band_id(s)
        stack_counts[si][sid] += 1
        all_stack_counts[sid] += 1
        combined_counts[sid] += 1

# ─── 8. Parse global distribution ───────────────────────────────────────────
global_dist = {}
with open(GLOBAL_DIST_FILE, encoding="utf-8") as f:
    for line in f:
        m = re.match(r'Band\s+(\d+)\s+done\.\s+Found:\s+(\d+)', line)
        if m:
            global_dist[int(m.group(1))] = int(m.group(2))
total_global = sum(global_dist.values())

# ─── 9. Write results ───────────────────────────────────────────────────────
print(f"Writing results to {OUTPUT_FILE}...")

with open(OUTPUT_FILE, "w", encoding="utf-8") as out:
    out.write("=" * 80 + "\n")
    out.write("17-CLUE SUDOKU - BAND & STACK DISTRIBUTION ANALYSIS\n")
    out.write("=" * 80 + "\n\n")
    out.write(f"Total 17-clue solution grids analysed: {len(grids)}\n")
    out.write(f"Total global ED grids: {total_global}\n")
    out.write(f"Each grid contributes 3 bands + 3 stacks = 6 entries.\n\n")

    # --- Combined ---
    out.write("-" * 80 + "\n")
    out.write("COMBINED BAND + STACK DISTRIBUTION (all 6 per grid)\n")
    out.write("-" * 80 + "\n")
    total_combined = sum(combined_counts.values())
    out.write(f"Total entries: {total_combined} ({len(grids)} grids x 6)\n\n")
    out.write(f"{'Band ID':>8} | {'17-Clue Count':>14} | {'17-Clue %':>10} | {'Global Count':>14} | {'Global %':>10} | {'Ratio':>8}\n")
    out.write("-" * 80 + "\n")
    for bid in sorted(combined_counts.keys()):
        cnt = combined_counts[bid]
        pct = 100.0 * cnt / total_combined
        gc = global_dist.get(bid, 0)
        gpct = 100.0 * gc / total_global if total_global > 0 else 0
        ratio = pct / gpct if gpct > 0 else float('inf')
        out.write(f"{bid:>8} | {cnt:>14} | {pct:>9.4f}% | {gc:>14} | {gpct:>9.4f}% | {ratio:>7.3f}x\n")

    # --- Band-only ---
    out.write("\n" + "-" * 80 + "\n")
    out.write("BAND-ONLY DISTRIBUTION (3 bands per grid, aggregated)\n")
    out.write("-" * 80 + "\n")
    total_all_bands = sum(all_band_counts.values())
    out.write(f"Total band entries: {total_all_bands} ({len(grids)} grids x 3)\n\n")
    out.write(f"{'Band ID':>8} | {'17-Clue Count':>14} | {'17-Clue %':>10} | {'Global Count':>14} | {'Global %':>10} | {'Ratio':>8}\n")
    out.write("-" * 80 + "\n")
    for bid in sorted(all_band_counts.keys()):
        cnt = all_band_counts[bid]
        pct = 100.0 * cnt / total_all_bands
        gc = global_dist.get(bid, 0)
        gpct = 100.0 * gc / total_global if total_global > 0 else 0
        ratio = pct / gpct if gpct > 0 else float('inf')
        out.write(f"{bid:>8} | {cnt:>14} | {pct:>9.4f}% | {gc:>14} | {gpct:>9.4f}% | {ratio:>7.3f}x\n")

    # --- Stack-only ---
    out.write("\n" + "-" * 80 + "\n")
    out.write("STACK-ONLY DISTRIBUTION (3 stacks per grid, aggregated)\n")
    out.write("-" * 80 + "\n")
    total_all_stacks = sum(all_stack_counts.values())
    out.write(f"Total stack entries: {total_all_stacks} ({len(grids)} grids x 3)\n\n")
    out.write(f"{'Band ID':>8} | {'17-Clue Count':>14} | {'17-Clue %':>10} | {'Global Count':>14} | {'Global %':>10} | {'Ratio':>8}\n")
    out.write("-" * 80 + "\n")
    for bid in sorted(all_stack_counts.keys()):
        cnt = all_stack_counts[bid]
        pct = 100.0 * cnt / total_all_stacks
        gc = global_dist.get(bid, 0)
        gpct = 100.0 * gc / total_global if total_global > 0 else 0
        ratio = pct / gpct if gpct > 0 else float('inf')
        out.write(f"{bid:>8} | {cnt:>14} | {pct:>9.4f}% | {gc:>14} | {gpct:>9.4f}% | {ratio:>7.3f}x\n")

    # --- Per-position breakdown ---
    for bi in range(3):
        out.write(f"\n" + "-" * 80 + "\n")
        out.write(f"BAND {bi} DISTRIBUTION (rows {bi*3}-{bi*3+2})\n")
        out.write("-" * 80 + "\n")
        total_bi = sum(band_counts[bi].values())
        out.write(f"Total: {total_bi}\n\n")
        out.write(f"{'Band ID':>8} | {'Count':>10} | {'%':>10} | {'Global %':>10} | {'Ratio':>8}\n")
        out.write("-" * 60 + "\n")
        for bid in sorted(band_counts[bi].keys()):
            cnt = band_counts[bi][bid]
            pct = 100.0 * cnt / total_bi
            gc = global_dist.get(bid, 0)
            gpct = 100.0 * gc / total_global if total_global > 0 else 0
            ratio = pct / gpct if gpct > 0 else float('inf')
            out.write(f"{bid:>8} | {cnt:>10} | {pct:>9.4f}% | {gpct:>9.4f}% | {ratio:>7.3f}x\n")

    for si in range(3):
        out.write(f"\n" + "-" * 80 + "\n")
        out.write(f"STACK {si} DISTRIBUTION (columns {si*3}-{si*3+2})\n")
        out.write("-" * 80 + "\n")
        total_si = sum(stack_counts[si].values())
        out.write(f"Total: {total_si}\n\n")
        out.write(f"{'Band ID':>8} | {'Count':>10} | {'%':>10} | {'Global %':>10} | {'Ratio':>8}\n")
        out.write("-" * 60 + "\n")
        for bid in sorted(stack_counts[si].keys()):
            cnt = stack_counts[si][bid]
            pct = 100.0 * cnt / total_si
            gc = global_dist.get(bid, 0)
            gpct = 100.0 * gc / total_global if total_global > 0 else 0
            ratio = pct / gpct if gpct > 0 else float('inf')
            out.write(f"{bid:>8} | {cnt:>10} | {pct:>9.4f}% | {gpct:>9.4f}% | {ratio:>7.3f}x\n")

    # --- Summary ---
    out.write("\n" + "=" * 80 + "\n")
    out.write("SUMMARY\n")
    out.write("=" * 80 + "\n\n")

    ratios = []
    for bid in combined_counts:
        cnt = combined_counts[bid]
        pct = cnt / total_combined
        gc = global_dist.get(bid, 0)
        gpct = gc / total_global if total_global > 0 else 0
        ratio = pct / gpct if gpct > 0 else float('inf')
        ratios.append((bid, cnt, pct, gpct, ratio))

    out.write("Top 20 OVERREPRESENTED bands in 17-clue puzzles (combined bands+stacks):\n")
    out.write(f"{'Band ID':>8} | {'Count':>8} | {'17-Clue %':>10} | {'Global %':>10} | {'Ratio':>8}\n")
    out.write("-" * 60 + "\n")
    for bid, cnt, pct, gpct, ratio in sorted(ratios, key=lambda x: -x[4])[:20]:
        out.write(f"{bid:>8} | {cnt:>8} | {100*pct:>9.4f}% | {100*gpct:>9.6f}% | {ratio:>7.3f}x\n")

    out.write("\nTop 20 UNDERREPRESENTED bands in 17-clue puzzles (combined bands+stacks):\n")
    out.write(f"{'Band ID':>8} | {'Count':>8} | {'17-Clue %':>10} | {'Global %':>10} | {'Ratio':>8}\n")
    out.write("-" * 60 + "\n")
    for bid, cnt, pct, gpct, ratio in sorted(ratios, key=lambda x: x[4])[:20]:
        out.write(f"{bid:>8} | {cnt:>8} | {100*pct:>9.4f}% | {100*gpct:>9.6f}% | {ratio:>7.3f}x\n")

    missing = [bid for bid in sorted(global_dist.keys()) if global_dist[bid] > 0 and bid not in combined_counts]
    out.write(f"\nBands present in global distribution but ABSENT from 17-clue puzzles: {len(missing)}\n")
    if missing:
        out.write("  IDs: " + ", ".join(str(b) for b in missing) + "\n")

    out.write(f"\nUnique band IDs appearing in 17-clue puzzles (combined): {len(combined_counts)}\n")
    out.write(f"Unique band IDs in global distribution (count > 0): {sum(1 for v in global_dist.values() if v > 0)}\n")

print("Done!")
