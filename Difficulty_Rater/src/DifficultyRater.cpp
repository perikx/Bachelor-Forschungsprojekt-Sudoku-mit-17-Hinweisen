#include "DifficultyRater.hpp"
#include <algorithm>

// ── Initialization ───────────────────────────────────────────────

void DifficultyRater::init_units() {
    for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 9; ++j) {
            row_cells_[i][j] = i * 9 + j;
            col_cells_[j][i] = i * 9 + j;
        }
    for (int b = 0; b < 9; ++b) {
        int r0 = (b / 3) * 3, c0 = (b % 3) * 3;
        for (int k = 0; k < 9; ++k)
            box_cells_[b][k] = (r0 + k / 3) * 9 + (c0 + k % 3);
    }
}

void DifficultyRater::init_grid(const std::string& puzzle_81) {
    init_units();
    grid_.fill(0);
    candidates_.fill(0b1111111110); // bits 1-9 set

    for (int i = 0; i < 81; ++i) {
        char ch = puzzle_81[i];
        if (ch >= '1' && ch <= '9') {
            place_digit(i, ch - '0');
        }
    }
}

void DifficultyRater::place_digit(int cell, int digit) {
    grid_[cell] = digit;
    candidates_[cell] = 0;

    int r = row_of(cell), c = col_of(cell), b = box_of(cell);
    for (int peer : row_cells_[r]) if (peer != cell) eliminate(peer, digit);
    for (int peer : col_cells_[c]) if (peer != cell) eliminate(peer, digit);
    for (int peer : box_cells_[b]) if (peer != cell) eliminate(peer, digit);
}

void DifficultyRater::eliminate(int cell, int digit) {
    candidates_[cell] &= ~digit_bit(digit);
}

int DifficultyRater::count_solvable_cells() {
    bool counted[81] = {};
    int count = 0;

    for (int i = 0; i < 81; ++i) {
        if (grid_[i] == 0 && popcount16(candidates_[i]) == 1) {
            counted[i] = true;
            ++count;
        }
    }

    for (int u = 0; u < 9; ++u) {
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int found = -1; int n = 0;
            for (int c : row_cells_[u])
                if (grid_[c] == 0 && (candidates_[c] & bit)) { found = c; ++n; }
            if (n == 1 && !counted[found]) { counted[found] = true; ++count; }

            found = -1; n = 0;
            for (int c : col_cells_[u])
                if (grid_[c] == 0 && (candidates_[c] & bit)) { found = c; ++n; }
            if (n == 1 && !counted[found]) { counted[found] = true; ++count; }

            found = -1; n = 0;
            for (int c : box_cells_[u])
                if (grid_[c] == 0 && (candidates_[c] & bit)) { found = c; ++n; }
            if (n == 1 && !counted[found]) { counted[found] = true; ++count; }
        }
    }
    return count;
}

// ── Direct placement helper ──────────────────────────────────────

DirectPlacement DifficultyRater::find_direct_placement(int elim_d, const int* elim, int ne, int units) {
    uint16_t bit = digit_bit(elim_d);

    // Hidden single: elim_d becomes unique in an allowed unit after removal
    uint16_t rows_done = 0, cols_done = 0, boxes_done = 0;
    for (int i = 0; i < ne; ++i) {
        int r = row_of(elim[i]);
        if ((units & kUnitRow) && !(rows_done & (1 << r))) {
            rows_done |= (1 << r);
            int cnt = 0; int last = -1;
            for (int c : row_cells_[r]) {
                if (grid_[c] != 0 || !(candidates_[c] & bit)) continue;
                bool skip = false;
                for (int j = 0; j < ne; ++j) if (elim[j] == c) { skip = true; break; }
                if (!skip) { last = c; ++cnt; }
            }
            if (cnt == 1) return {last, elim_d};
        }

        int col = col_of(elim[i]);
        if ((units & kUnitCol) && !(cols_done & (1 << col))) {
            cols_done |= (1 << col);
            int cnt = 0; int last = -1;
            for (int c : col_cells_[col]) {
                if (grid_[c] != 0 || !(candidates_[c] & bit)) continue;
                bool skip = false;
                for (int j = 0; j < ne; ++j) if (elim[j] == c) { skip = true; break; }
                if (!skip) { last = c; ++cnt; }
            }
            if (cnt == 1) return {last, elim_d};
        }

        int b = box_of(elim[i]);
        if ((units & kUnitBox) && !(boxes_done & (1 << b))) {
            boxes_done |= (1 << b);
            int cnt = 0; int last = -1;
            for (int c : box_cells_[b]) {
                if (grid_[c] != 0 || !(candidates_[c] & bit)) continue;
                bool skip = false;
                for (int j = 0; j < ne; ++j) if (elim[j] == c) { skip = true; break; }
                if (!skip) { last = c; ++cnt; }
            }
            if (cnt == 1) return {last, elim_d};
        }
    }

    return {-1, -1};
}

// ── Main rating loop ─────────────────────────────────────────────

RatingResult DifficultyRater::rate(const std::string& puzzle_81) {
    int initial_clues = 0;
    for (char ch : puzzle_81)
        if (ch >= '1' && ch <= '9') ++initial_clues;

    init_grid(puzzle_81);

    RatingResult result{};
    result.hardest_technique = Technique::None;
    result.ser_rating = 0.0;

    auto update = [&](Technique t) {
        result.technique_counts[static_cast<int>(t)]++;
        if (technique_ser(t) > result.ser_rating) {
            result.ser_rating = technique_ser(t);
            result.hardest_technique = t;
        }
    };

    long long solvable_sum = 0;
    int       solvable_steps = 0;

    bool progress = true;
    while (progress) {
        progress = false;

        int solvable = count_solvable_cells();
        if (solvable == 1) result.bottleneck_count++;
        if (solvable > 0) {
            solvable_sum += solvable;
            ++solvable_steps;
        }

        // Techniques in SE v1.2.1 difficulty order
        if (apply_full_house())            { update(Technique::FullHouse);          progress = true; continue; }
        if (apply_hidden_singles_block())   { update(Technique::HiddenSingleBlock);  progress = true; continue; }
        if (apply_hidden_singles_line())    { update(Technique::HiddenSingleLine);   progress = true; continue; }
        if (apply_direct_pointing())        { update(Technique::DirectPointing);     progress = true; continue; }
        if (apply_direct_claiming())        { update(Technique::DirectClaiming);     progress = true; continue; }
        if (apply_direct_hidden_pairs())    { update(Technique::DirectHiddenPair);   progress = true; continue; }
        if (apply_naked_singles())          { update(Technique::NakedSingle);        progress = true; continue; }
        if (apply_direct_hidden_triples())  { update(Technique::DirectHiddenTriple); progress = true; continue; }
        if (apply_pointing())               { update(Technique::Pointing);           progress = true; continue; }
        if (apply_claiming())               { update(Technique::Claiming);           progress = true; continue; }
        if (apply_naked_pairs())            { update(Technique::NakedPair);          progress = true; continue; }
        if (apply_xwing())                  { update(Technique::XWing);              progress = true; continue; }
        if (apply_hidden_pairs())           { update(Technique::HiddenPair);         progress = true; continue; }
        if (apply_naked_triples())          { update(Technique::NakedTriple);        progress = true; continue; }
        if (apply_swordfish())              { update(Technique::Swordfish);          progress = true; continue; }
        if (apply_hidden_triples())         { update(Technique::HiddenTriple);       progress = true; continue; }
    }

    result.solved = true;
    result.total_steps = 0;
    for (int i = 0; i < 81; ++i) {
        if (grid_[i] != 0) result.total_steps++;
        else result.solved = false;
    }
    result.total_steps -= initial_clues;

    if (solvable_steps > 0) {
        result.mean_solvable = double(solvable_sum) / double(solvable_steps);
        result.dependency    = 1.0 / result.mean_solvable;
    } else {
        result.mean_solvable = 0.0;
        result.dependency    = 0.0;
    }

    if (!result.solved) {
        result.hardest_technique = Technique::Unsolved;
        result.ser_rating = 5.0;
    }

    return result;
}

// ══════════════════════════════════════════════════════════════════
//  Technique implementations  (SE v1.2.1 order)
// ══════════════════════════════════════════════════════════════════

// ── 1.0  Full House ──────────────────────────────────────────────

bool DifficultyRater::apply_full_house() {
    auto check_unit = [&](const std::array<int, 9>& unit) -> bool {
        int empty = -1, empty_count = 0;
        for (int c : unit) {
            if (grid_[c] == 0) { empty = c; ++empty_count; }
        }
        if (empty_count == 1) {
            int d = lowest_digit(candidates_[empty]);
            place_digit(empty, d);
            return true;
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u])) return true;
        if (check_unit(col_cells_[u])) return true;
        if (check_unit(box_cells_[u])) return true;
    }
    return false;
}

// ── 1.2  Hidden Single (Block) ───────────────────────────────────

bool DifficultyRater::apply_hidden_singles_block() {
    for (int b = 0; b < 9; ++b) {
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int found = -1, n = 0;
            for (int c : box_cells_[b])
                if (grid_[c] == 0 && (candidates_[c] & bit)) { found = c; ++n; }
            if (n == 1 && found >= 0) {
                place_digit(found, d);
                return true;
            }
        }
    }
    return false;
}

// ── 1.5  Hidden Single (Line) ────────────────────────────────────

bool DifficultyRater::apply_hidden_singles_line() {
    for (int u = 0; u < 9; ++u) {
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int found = -1, n = 0;
            for (int c : row_cells_[u])
                if (grid_[c] == 0 && (candidates_[c] & bit)) { found = c; ++n; }
            if (n == 1 && found >= 0) { place_digit(found, d); return true; }

            found = -1; n = 0;
            for (int c : col_cells_[u])
                if (grid_[c] == 0 && (candidates_[c] & bit)) { found = c; ++n; }
            if (n == 1 && found >= 0) { place_digit(found, d); return true; }
        }
    }
    return false;
}

// ── 1.7  Direct Pointing ─────────────────────────────────────────
// Hidden single must appear in another box along the line (as in SE).

bool DifficultyRater::apply_direct_pointing() {
    for (int b = 0; b < 9; ++b) {
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int rows_mask = 0, cols_mask = 0, count = 0;
            for (int c : box_cells_[b]) {
                if (grid_[c] == 0 && (candidates_[c] & bit)) {
                    rows_mask |= (1 << row_of(c));
                    cols_mask |= (1 << col_of(c));
                    ++count;
                }
            }
            if (count < 2) continue;

            if (popcount16(rows_mask) == 1) {
                int r = __builtin_ctz(rows_mask);
                int elim[9]; int ne = 0;
                for (int c : row_cells_[r])
                    if (box_of(c) != b && grid_[c] == 0 && (candidates_[c] & bit))
                        elim[ne++] = c;
                if (ne > 0) {
                    auto dp = find_direct_placement(d, elim, ne, kUnitBox);
                    if (dp.cell >= 0) {
                        for (int j = 0; j < ne; ++j) eliminate(elim[j], d);
                        place_digit(dp.cell, dp.digit);
                        return true;
                    }
                }
            }
            if (popcount16(cols_mask) == 1) {
                int col = __builtin_ctz(cols_mask);
                int elim[9]; int ne = 0;
                for (int c : col_cells_[col])
                    if (box_of(c) != b && grid_[c] == 0 && (candidates_[c] & bit))
                        elim[ne++] = c;
                if (ne > 0) {
                    auto dp = find_direct_placement(d, elim, ne, kUnitBox);
                    if (dp.cell >= 0) {
                        for (int j = 0; j < ne; ++j) eliminate(elim[j], d);
                        place_digit(dp.cell, dp.digit);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// ── 1.9  Direct Claiming ─────────────────────────────────────────
// Hidden single must appear in a parallel line through the box (as in SE).

bool DifficultyRater::apply_direct_claiming() {
    for (int u = 0; u < 9; ++u) {
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int box_mask = 0, count = 0;
            for (int c : row_cells_[u]) {
                if (grid_[c] == 0 && (candidates_[c] & bit)) {
                    box_mask |= (1 << box_of(c));
                    ++count;
                }
            }
            if (count >= 2 && popcount16(box_mask) == 1) {
                int b = __builtin_ctz(box_mask);
                int elim[9]; int ne = 0;
                for (int c : box_cells_[b])
                    if (row_of(c) != u && grid_[c] == 0 && (candidates_[c] & bit))
                        elim[ne++] = c;
                if (ne > 0) {
                    auto dp = find_direct_placement(d, elim, ne, kUnitRow);
                    if (dp.cell >= 0) {
                        for (int j = 0; j < ne; ++j) eliminate(elim[j], d);
                        place_digit(dp.cell, dp.digit);
                        return true;
                    }
                }
            }
        }
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int box_mask = 0, count = 0;
            for (int c : col_cells_[u]) {
                if (grid_[c] == 0 && (candidates_[c] & bit)) {
                    box_mask |= (1 << box_of(c));
                    ++count;
                }
            }
            if (count >= 2 && popcount16(box_mask) == 1) {
                int b = __builtin_ctz(box_mask);
                int elim[9]; int ne = 0;
                for (int c : box_cells_[b])
                    if (col_of(c) != u && grid_[c] == 0 && (candidates_[c] & bit))
                        elim[ne++] = c;
                if (ne > 0) {
                    auto dp = find_direct_placement(d, elim, ne, kUnitCol);
                    if (dp.cell >= 0) {
                        for (int j = 0; j < ne; ++j) eliminate(elim[j], d);
                        place_digit(dp.cell, dp.digit);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// ── 2.0  Direct Hidden Pair ──────────────────────────────────────

bool DifficultyRater::apply_direct_hidden_pairs() {
    auto check_unit = [&](const std::array<int, 9>& unit, int unit_type) -> bool {
        for (int d1 = 1; d1 <= 9; ++d1) {
            uint16_t b1 = digit_bit(d1);
            int cells1[9]; int n1 = 0;
            for (int c : unit)
                if (grid_[c] == 0 && (candidates_[c] & b1))
                    cells1[n1++] = c;
            if (n1 != 2) continue;

            for (int d2 = d1 + 1; d2 <= 9; ++d2) {
                uint16_t b2 = digit_bit(d2);
                int cells2[9]; int n2 = 0;
                for (int c : unit)
                    if (grid_[c] == 0 && (candidates_[c] & b2))
                        cells2[n2++] = c;
                if (n2 != 2) continue;
                if (cells1[0] != cells2[0] || cells1[1] != cells2[1]) continue;

                uint16_t keep = b1 | b2;
                uint16_t remove0 = candidates_[cells1[0]] & ~keep;
                uint16_t remove1 = candidates_[cells1[1]] & ~keep;
                if (!remove0 && !remove1) continue;

                uint16_t all_removed = remove0 | remove1;
                uint16_t rem = all_removed;
                while (rem) {
                    int e = lowest_digit(rem);
                    rem &= rem - 1;
                    uint16_t ebit = digit_bit(e);

                    int losing[2]; int nl = 0;
                    if (remove0 & ebit) losing[nl++] = cells1[0];
                    if (remove1 & ebit) losing[nl++] = cells1[1];

                    auto dp = find_direct_placement(e, losing, nl, unit_type);
                    if (dp.cell >= 0) {
                        candidates_[cells1[0]] &= keep;
                        candidates_[cells1[1]] &= keep;
                        place_digit(dp.cell, dp.digit);
                        return true;
                    }
                }
            }
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u], kUnitRow)) return true;
        if (check_unit(col_cells_[u], kUnitCol)) return true;
        if (check_unit(box_cells_[u], kUnitBox)) return true;
    }
    return false;
}

// ── 2.3  Naked Single ────────────────────────────────────────────

bool DifficultyRater::apply_naked_singles() {
    for (int i = 0; i < 81; ++i) {
        if (grid_[i] == 0 && popcount16(candidates_[i]) == 1) {
            int d = lowest_digit(candidates_[i]);
            place_digit(i, d);
            return true;
        }
    }
    return false;
}

// ── 2.5  Direct Hidden Triple ────────────────────────────────────

bool DifficultyRater::apply_direct_hidden_triples() {
    auto check_unit = [&](const std::array<int, 9>& unit, int unit_type) -> bool {
        for (int d1 = 1; d1 <= 9; ++d1) {
            uint16_t b1 = digit_bit(d1);
            uint16_t mask1 = 0; int n1 = 0;
            for (int k = 0; k < 9; ++k) {
                int c = unit[k];
                if (grid_[c] == 0 && (candidates_[c] & b1)) { mask1 |= (1 << k); ++n1; }
            }
            if (n1 < 2 || n1 > 3) continue;

            for (int d2 = d1 + 1; d2 <= 9; ++d2) {
                uint16_t b2 = digit_bit(d2);
                uint16_t mask2 = 0; int n2 = 0;
                for (int k = 0; k < 9; ++k) {
                    int c = unit[k];
                    if (grid_[c] == 0 && (candidates_[c] & b2)) { mask2 |= (1 << k); ++n2; }
                }
                if (n2 < 2 || n2 > 3) continue;

                for (int d3 = d2 + 1; d3 <= 9; ++d3) {
                    uint16_t b3 = digit_bit(d3);
                    uint16_t mask3 = 0; int n3 = 0;
                    for (int k = 0; k < 9; ++k) {
                        int c = unit[k];
                        if (grid_[c] == 0 && (candidates_[c] & b3)) { mask3 |= (1 << k); ++n3; }
                    }
                    if (n3 < 2 || n3 > 3) continue;

                    uint16_t combo = mask1 | mask2 | mask3;
                    if (popcount16(combo) != 3) continue;

                    uint16_t keep = b1 | b2 | b3;

                    int triple_cells[3]; int ti = 0;
                    uint16_t tmp = combo;
                    while (tmp) {
                        int k = __builtin_ctz(tmp);
                        tmp &= tmp - 1;
                        triple_cells[ti++] = unit[k];
                    }

                    bool has_removals = false;
                    for (int idx = 0; idx < 3; ++idx)
                        if (candidates_[triple_cells[idx]] & ~keep) { has_removals = true; break; }
                    if (!has_removals) continue;

                    uint16_t all_removed = 0;
                    uint16_t cell_removes[3];
                    for (int idx = 0; idx < 3; ++idx) {
                        cell_removes[idx] = candidates_[triple_cells[idx]] & ~keep;
                        all_removed |= cell_removes[idx];
                    }

                    uint16_t rem = all_removed;
                    while (rem) {
                        int e = lowest_digit(rem);
                        rem &= rem - 1;
                        uint16_t ebit = digit_bit(e);

                        int losing[3]; int nl = 0;
                        for (int idx = 0; idx < 3; ++idx)
                            if (cell_removes[idx] & ebit)
                                losing[nl++] = triple_cells[idx];

                        auto dp = find_direct_placement(e, losing, nl, unit_type);
                        if (dp.cell >= 0) {
                            for (int idx = 0; idx < 3; ++idx)
                                candidates_[triple_cells[idx]] &= keep;
                            place_digit(dp.cell, dp.digit);
                            return true;
                        }
                    }
                }
            }
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u], kUnitRow)) return true;
        if (check_unit(col_cells_[u], kUnitCol)) return true;
        if (check_unit(box_cells_[u], kUnitBox)) return true;
    }
    return false;
}

// ── 2.6  Pointing (elimination only) ─────────────────────────────

bool DifficultyRater::apply_pointing() {
    for (int b = 0; b < 9; ++b) {
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int rows_mask = 0, cols_mask = 0, count = 0;
            for (int c : box_cells_[b]) {
                if (grid_[c] == 0 && (candidates_[c] & bit)) {
                    rows_mask |= (1 << row_of(c));
                    cols_mask |= (1 << col_of(c));
                    ++count;
                }
            }
            if (count < 2) continue;

            if (popcount16(rows_mask) == 1) {
                int r = __builtin_ctz(rows_mask);
                bool prog = false;
                for (int c : row_cells_[r]) {
                    if (box_of(c) != b && grid_[c] == 0 && (candidates_[c] & bit)) {
                        eliminate(c, d);
                        prog = true;
                    }
                }
                if (prog) return true;
            }
            if (popcount16(cols_mask) == 1) {
                int col = __builtin_ctz(cols_mask);
                bool prog = false;
                for (int c : col_cells_[col]) {
                    if (box_of(c) != b && grid_[c] == 0 && (candidates_[c] & bit)) {
                        eliminate(c, d);
                        prog = true;
                    }
                }
                if (prog) return true;
            }
        }
    }
    return false;
}

// ── 2.8  Claiming (elimination only) ─────────────────────────────

bool DifficultyRater::apply_claiming() {
    auto claim = [&](const std::array<int, 9>& line) -> bool {
        bool prog = false;
        for (int d = 1; d <= 9; ++d) {
            uint16_t bit = digit_bit(d);
            int box_mask = 0, count = 0;
            for (int c : line) {
                if (grid_[c] == 0 && (candidates_[c] & bit)) {
                    box_mask |= (1 << box_of(c));
                    ++count;
                }
            }
            if (count < 2 || popcount16(box_mask) != 1) continue;
            int b = __builtin_ctz(box_mask);
            for (int c : box_cells_[b]) {
                bool in_line = false;
                for (int lc : line) if (lc == c) { in_line = true; break; }
                if (!in_line && grid_[c] == 0 && (candidates_[c] & bit)) {
                    eliminate(c, d);
                    prog = true;
                }
            }
            if (prog) return true;
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (claim(row_cells_[u])) return true;
        if (claim(col_cells_[u])) return true;
    }
    return false;
}

// ── 3.0  Naked Pair ──────────────────────────────────────────────

bool DifficultyRater::apply_naked_pairs() {
    auto check_unit = [&](const std::array<int, 9>& unit) -> bool {
        for (int i = 0; i < 9; ++i) {
            int ci = unit[i];
            if (grid_[ci] != 0 || popcount16(candidates_[ci]) != 2) continue;
            for (int j = i + 1; j < 9; ++j) {
                int cj = unit[j];
                if (grid_[cj] != 0) continue;
                if (candidates_[ci] == candidates_[cj]) {
                    uint16_t pair = candidates_[ci];
                    bool prog = false;
                    for (int k = 0; k < 9; ++k) {
                        int ck = unit[k];
                        if (k == i || k == j || grid_[ck] != 0) continue;
                        if (candidates_[ck] & pair) {
                            candidates_[ck] &= ~pair;
                            prog = true;
                        }
                    }
                    if (prog) return true;
                }
            }
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u])) return true;
        if (check_unit(col_cells_[u])) return true;
        if (check_unit(box_cells_[u])) return true;
    }
    return false;
}

// ── 3.2  X-Wing ──────────────────────────────────────────────────

bool DifficultyRater::apply_xwing() {
    for (int d = 1; d <= 9; ++d) {
        uint16_t bit = digit_bit(d);

        uint16_t row_col_mask[9] = {};
        for (int r = 0; r < 9; ++r)
            for (int c : row_cells_[r])
                if (grid_[c] == 0 && (candidates_[c] & bit))
                    row_col_mask[r] |= (1 << col_of(c));

        for (int r1 = 0; r1 < 9; ++r1) {
            if (popcount16(row_col_mask[r1]) != 2) continue;
            for (int r2 = r1+1; r2 < 9; ++r2) {
                if (row_col_mask[r1] != row_col_mask[r2]) continue;
                bool prog = false;
                uint16_t cols = row_col_mask[r1];
                while (cols) {
                    int col = __builtin_ctz(cols);
                    cols &= cols - 1;
                    for (int c : col_cells_[col]) {
                        int r = row_of(c);
                        if (r != r1 && r != r2 && grid_[c] == 0 && (candidates_[c] & bit)) {
                            eliminate(c, d);
                            prog = true;
                        }
                    }
                }
                if (prog) return true;
            }
        }

        uint16_t col_row_mask[9] = {};
        for (int c = 0; c < 9; ++c)
            for (int cell : col_cells_[c])
                if (grid_[cell] == 0 && (candidates_[cell] & bit))
                    col_row_mask[c] |= (1 << row_of(cell));

        for (int c1 = 0; c1 < 9; ++c1) {
            if (popcount16(col_row_mask[c1]) != 2) continue;
            for (int c2 = c1+1; c2 < 9; ++c2) {
                if (col_row_mask[c1] != col_row_mask[c2]) continue;
                bool prog = false;
                uint16_t rows = col_row_mask[c1];
                while (rows) {
                    int row = __builtin_ctz(rows);
                    rows &= rows - 1;
                    for (int cell : row_cells_[row]) {
                        int col = col_of(cell);
                        if (col != c1 && col != c2 && grid_[cell] == 0 && (candidates_[cell] & bit)) {
                            eliminate(cell, d);
                            prog = true;
                        }
                    }
                }
                if (prog) return true;
            }
        }
    }
    return false;
}

// ── 3.4  Hidden Pair ─────────────────────────────────────────────

bool DifficultyRater::apply_hidden_pairs() {
    auto check_unit = [&](const std::array<int, 9>& unit) -> bool {
        for (int d1 = 1; d1 <= 9; ++d1) {
            uint16_t b1 = digit_bit(d1);
            int cells1[9]; int n1 = 0;
            for (int c : unit)
                if (grid_[c] == 0 && (candidates_[c] & b1))
                    cells1[n1++] = c;
            if (n1 != 2) continue;

            for (int d2 = d1 + 1; d2 <= 9; ++d2) {
                uint16_t b2 = digit_bit(d2);
                int cells2[9]; int n2 = 0;
                for (int c : unit)
                    if (grid_[c] == 0 && (candidates_[c] & b2))
                        cells2[n2++] = c;
                if (n2 != 2) continue;
                if (cells1[0] == cells2[0] && cells1[1] == cells2[1]) {
                    uint16_t keep = b1 | b2;
                    bool prog = false;
                    for (int idx = 0; idx < 2; ++idx) {
                        if (candidates_[cells1[idx]] & ~keep) {
                            candidates_[cells1[idx]] &= keep;
                            prog = true;
                        }
                    }
                    if (prog) return true;
                }
            }
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u])) return true;
        if (check_unit(col_cells_[u])) return true;
        if (check_unit(box_cells_[u])) return true;
    }
    return false;
}

// ── 3.6  Naked Triple ────────────────────────────────────────────

bool DifficultyRater::apply_naked_triples() {
    auto check_unit = [&](const std::array<int, 9>& unit) -> bool {
        int idx[9]; int n = 0;
        for (int k = 0; k < 9; ++k) {
            int c = unit[k];
            if (grid_[c] == 0 && popcount16(candidates_[c]) >= 2
                               && popcount16(candidates_[c]) <= 3)
                idx[n++] = k;
        }
        if (n < 3) return false;

        for (int a = 0; a < n; ++a)
        for (int b = a+1; b < n; ++b)
        for (int cc = b+1; cc < n; ++cc) {
            int ca = unit[idx[a]], cb = unit[idx[b]], ccc = unit[idx[cc]];
            uint16_t combo = candidates_[ca] | candidates_[cb] | candidates_[ccc];
            if (popcount16(combo) != 3) continue;
            bool prog = false;
            for (int k = 0; k < 9; ++k) {
                int c = unit[k];
                if (c == ca || c == cb || c == ccc || grid_[c] != 0) continue;
                if (candidates_[c] & combo) {
                    candidates_[c] &= ~combo;
                    prog = true;
                }
            }
            if (prog) return true;
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u])) return true;
        if (check_unit(col_cells_[u])) return true;
        if (check_unit(box_cells_[u])) return true;
    }
    return false;
}

// ── 3.8  Swordfish ───────────────────────────────────────────────

bool DifficultyRater::apply_swordfish() {
    for (int d = 1; d <= 9; ++d) {
        uint16_t bit = digit_bit(d);

        uint16_t row_col_mask[9] = {};
        for (int r = 0; r < 9; ++r)
            for (int c : row_cells_[r])
                if (grid_[c] == 0 && (candidates_[c] & bit))
                    row_col_mask[r] |= (1 << col_of(c));

        for (int r1 = 0; r1 < 9; ++r1) {
            int n1 = popcount16(row_col_mask[r1]);
            if (n1 < 2 || n1 > 3) continue;
            for (int r2 = r1+1; r2 < 9; ++r2) {
                int n2 = popcount16(row_col_mask[r2]);
                if (n2 < 2 || n2 > 3) continue;
                for (int r3 = r2+1; r3 < 9; ++r3) {
                    int n3 = popcount16(row_col_mask[r3]);
                    if (n3 < 2 || n3 > 3) continue;
                    uint16_t combo = row_col_mask[r1] | row_col_mask[r2] | row_col_mask[r3];
                    if (popcount16(combo) != 3) continue;
                    bool prog = false;
                    uint16_t cols = combo;
                    while (cols) {
                        int col = __builtin_ctz(cols);
                        cols &= cols - 1;
                        for (int cell : col_cells_[col]) {
                            int r = row_of(cell);
                            if (r != r1 && r != r2 && r != r3
                                && grid_[cell] == 0 && (candidates_[cell] & bit)) {
                                eliminate(cell, d);
                                prog = true;
                            }
                        }
                    }
                    if (prog) return true;
                }
            }
        }

        uint16_t col_row_mask[9] = {};
        for (int c = 0; c < 9; ++c)
            for (int cell : col_cells_[c])
                if (grid_[cell] == 0 && (candidates_[cell] & bit))
                    col_row_mask[c] |= (1 << row_of(cell));

        for (int c1 = 0; c1 < 9; ++c1) {
            int n1 = popcount16(col_row_mask[c1]);
            if (n1 < 2 || n1 > 3) continue;
            for (int c2 = c1+1; c2 < 9; ++c2) {
                int n2 = popcount16(col_row_mask[c2]);
                if (n2 < 2 || n2 > 3) continue;
                for (int c3 = c2+1; c3 < 9; ++c3) {
                    int n3 = popcount16(col_row_mask[c3]);
                    if (n3 < 2 || n3 > 3) continue;
                    uint16_t combo = col_row_mask[c1] | col_row_mask[c2] | col_row_mask[c3];
                    if (popcount16(combo) != 3) continue;
                    bool prog = false;
                    uint16_t rows = combo;
                    while (rows) {
                        int row = __builtin_ctz(rows);
                        rows &= rows - 1;
                        for (int cell : row_cells_[row]) {
                            int col = col_of(cell);
                            if (col != c1 && col != c2 && col != c3
                                && grid_[cell] == 0 && (candidates_[cell] & bit)) {
                                eliminate(cell, d);
                                prog = true;
                            }
                        }
                    }
                    if (prog) return true;
                }
            }
        }
    }
    return false;
}

// ── 4.0  Hidden Triple ───────────────────────────────────────────

bool DifficultyRater::apply_hidden_triples() {
    auto check_unit = [&](const std::array<int, 9>& unit) -> bool {
        for (int d1 = 1; d1 <= 9; ++d1) {
            uint16_t b1 = digit_bit(d1);
            uint16_t mask1 = 0; int n1 = 0;
            for (int k = 0; k < 9; ++k) {
                int c = unit[k];
                if (grid_[c] == 0 && (candidates_[c] & b1)) { mask1 |= (1 << k); ++n1; }
            }
            if (n1 < 2 || n1 > 3) continue;

            for (int d2 = d1 + 1; d2 <= 9; ++d2) {
                uint16_t b2 = digit_bit(d2);
                uint16_t mask2 = 0; int n2 = 0;
                for (int k = 0; k < 9; ++k) {
                    int c = unit[k];
                    if (grid_[c] == 0 && (candidates_[c] & b2)) { mask2 |= (1 << k); ++n2; }
                }
                if (n2 < 2 || n2 > 3) continue;

                for (int d3 = d2 + 1; d3 <= 9; ++d3) {
                    uint16_t b3 = digit_bit(d3);
                    uint16_t mask3 = 0; int n3 = 0;
                    for (int k = 0; k < 9; ++k) {
                        int c = unit[k];
                        if (grid_[c] == 0 && (candidates_[c] & b3)) { mask3 |= (1 << k); ++n3; }
                    }
                    if (n3 < 2 || n3 > 3) continue;

                    uint16_t combo = mask1 | mask2 | mask3;
                    if (popcount16(combo) != 3) continue;

                    uint16_t keep = b1 | b2 | b3;
                    bool prog = false;
                    uint16_t tmp = combo;
                    while (tmp) {
                        int k = __builtin_ctz(tmp);
                        tmp &= tmp - 1;
                        int c = unit[k];
                        if (candidates_[c] & ~keep) {
                            candidates_[c] &= keep;
                            prog = true;
                        }
                    }
                    if (prog) return true;
                }
            }
        }
        return false;
    };

    for (int u = 0; u < 9; ++u) {
        if (check_unit(row_cells_[u])) return true;
        if (check_unit(col_cells_[u])) return true;
        if (check_unit(box_cells_[u])) return true;
    }
    return false;
}
