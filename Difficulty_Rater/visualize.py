#!/usr/bin/env python3
"""
Visualize Difficulty Rater results.

Reads a CSV produced by the C++ rater with columns:
    index, ser_rating, hardest_technique, steps, bottlenecks,
    dependency, mean_solvable, solved

Produces:
    - SER rating histogram
    - Technique distribution bar chart
    - Bottleneck count histogram
    - Dependency histogram
    - SER vs Dependency scatter (Pelánek-style 2D difficulty space)
    - Boxplots of bottlenecks and dependency grouped by hardest technique
"""
import argparse
import sys
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
import pandas as pd

TECH_ORDER = [
    "Full House",
    "Hidden Single (Block)",
    "Hidden Single (Line)",
    "Direct Pointing",
    "Direct Claiming",
    "Direct Hidden Pair",
    "Naked Single",
    "Direct Hidden Triple",
    "Pointing",
    "Claiming",
    "Naked Pair",
    "X-Wing",
    "Hidden Pair",
    "Naked Triple",
    "Swordfish",
    "Hidden Triple",
    "Unsolved (>HTriple)",
]


def load(csv_path: Path) -> pd.DataFrame:
    df = pd.read_csv(csv_path)
    # Normalize booleans
    if df["solved"].dtype == object:
        df["solved"] = df["solved"].astype(str).str.lower() == "true"
    return df


def fig_ser_hist(df, outdir):
    fig, ax = plt.subplots(figsize=(7, 4))
    bins = np.arange(0.9, 5.2, 0.1)
    ax.hist(df["ser_rating"], bins=bins, edgecolor="black", alpha=0.8)
    ax.set_xlabel("SER rating")
    ax.set_ylabel("# puzzles")
    ax.set_title(f"SER rating distribution (n={len(df)})")
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    fig.savefig(outdir / "ser_histogram.png", dpi=150)
    plt.close(fig)


def fig_technique_bars(df, outdir):
    counts = df["hardest_technique"].value_counts()
    # Keep canonical order where possible
    labels = [t for t in TECH_ORDER if t in counts.index]
    values = [counts[t] for t in labels]

    fig, ax = plt.subplots(figsize=(8, 4.5))
    ax.bar(labels, values, edgecolor="black", alpha=0.85)
    ax.set_ylabel("# puzzles")
    ax.set_title("Hardest technique required")
    for i, v in enumerate(values):
        ax.text(i, v, f"{v}\n({100*v/len(df):.1f}%)",
                ha="center", va="bottom", fontsize=8)
    plt.setp(ax.get_xticklabels(), rotation=30, ha="right")
    ax.grid(True, axis="y", alpha=0.3)
    fig.tight_layout()
    fig.savefig(outdir / "technique_distribution.png", dpi=150)
    plt.close(fig)


def fig_bottleneck_hist(df, outdir):
    fig, ax = plt.subplots(figsize=(7, 4))
    max_b = int(df["bottlenecks"].max())
    bins = np.arange(-0.5, max_b + 1.5, 1)
    ax.hist(df["bottlenecks"], bins=bins, edgecolor="black", alpha=0.8,
            color="tab:orange")
    ax.set_xlabel("Bottleneck count (steps with exactly 1 solvable cell)")
    ax.set_ylabel("# puzzles")
    ax.set_title("Bottleneck distribution")
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    fig.savefig(outdir / "bottleneck_histogram.png", dpi=150)
    plt.close(fig)


def fig_dependency_hist(df, outdir):
    fig, ax = plt.subplots(figsize=(7, 4))
    ax.hist(df["dependency"], bins=40, edgecolor="black", alpha=0.8,
            color="tab:green")
    ax.set_xlabel("Dependency  (1 / mean solvable cells per step)")
    ax.set_ylabel("# puzzles")
    ax.set_title("Pelánek-style dependency distribution")
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    fig.savefig(outdir / "dependency_histogram.png", dpi=150)
    plt.close(fig)


def fig_ser_vs_dependency(df, outdir):
    """Paper main figure: 2D difficulty space (SER × dependency).

    Colored scatter by hardest_technique + marginal histograms.
    Jitter on SER because it's a discrete axis.
    """
    rng = np.random.default_rng(0)
    jitter = rng.uniform(-0.08, 0.08, size=len(df))
    x = df["ser_rating"].values + jitter
    y = df["dependency"].values

    # Color per technique, Unsolved visually isolated in red
    cmap = {
        "Full House":              "#2ca02c",
        "Hidden Single (Block)":   "#55a868",
        "Hidden Single (Line)":    "#98df8a",
        "Direct Pointing":         "#ff7f0e",
        "Direct Claiming":         "#bcbd22",
        "Direct Hidden Pair":      "#17becf",
        "Naked Single":            "#4c72b0",
        "Direct Hidden Triple":    "#e377c2",
        "Pointing":                "#c44e52",
        "Claiming":                "#8172b2",
        "Naked Pair":              "#ccb974",
        "X-Wing":                  "#da8bc3",
        "Hidden Pair":             "#64b5cd",
        "Naked Triple":            "#937860",
        "Swordfish":               "#8c8c8c",
        "Hidden Triple":           "#7f7f7f",
        "Unsolved (>HTriple)":     "#d62728",
    }

    fig = plt.figure(figsize=(10, 7))
    gs = fig.add_gridspec(2, 2, width_ratios=(5, 1), height_ratios=(1, 5),
                          left=0.08, right=0.98, bottom=0.08, top=0.94,
                          wspace=0.03, hspace=0.03)
    ax = fig.add_subplot(gs[1, 0])
    ax_top = fig.add_subplot(gs[0, 0], sharex=ax)
    ax_right = fig.add_subplot(gs[1, 1], sharey=ax)

    # Scatter per technique (drawing Unsolved last so it's on top)
    # TECH_ORDER already ends with the Unsolved bucket, so it is drawn last
    # (on top) without any reordering needed.
    draw_order = [t for t in TECH_ORDER if t in df["hardest_technique"].unique()]

    for t in draw_order:
        mask = (df["hardest_technique"] == t).values
        ax.scatter(x[mask], y[mask],
                   s=6, alpha=0.35, linewidths=0,
                   color=cmap.get(t, "#333333"), label=f"{t} (n={mask.sum()})")

    ax.set_xlabel("SER rating (technique difficulty)")
    ax.set_ylabel("Dependency  (1 / mean solvable cells per step)")
    ax.set_xlim(0.5, 5.5)
    ax.grid(True, alpha=0.3)

    # Mark the gap between Hidden Triple (4.0) and Unsolved (5.0) as
    # "not implemented" — everything harder than Hidden Triple gets bucketed
    # at SER=5.0, so the band 3.9..4.9 is empty by construction, not by data.
    ax.axvspan(4.1, 4.9, color="#d0d0d0", alpha=0.5, zorder=0)
    ax.axvline(4.1, color="#555555", linestyle="--", linewidth=1, zorder=1)
    ax.axvline(4.9, color="#555555", linestyle="--", linewidth=1, zorder=1)
    ax.text(4.5, ax.get_ylim()[1] * 0.97,
            "not implemented\n(chains / guessing)",
            ha="center", va="top", fontsize=8, style="italic",
            color="#444444",
            bbox=dict(boxstyle="round,pad=0.3",
                      facecolor="white", edgecolor="#888888", alpha=0.9))

    leg = ax.legend(loc="upper left", fontsize=8, framealpha=0.9,
                    markerscale=2.5)
    for lh in leg.legend_handles:
        lh.set_alpha(1.0)

    # Marginal histograms
    ax_top.hist(x, bins=60, color="#555555", edgecolor="none")
    ax_top.set_ylabel("#", fontsize=8)
    ax_top.tick_params(axis="x", labelbottom=False)
    ax_top.grid(True, alpha=0.3)
    ax_top.set_title(
        f"SER × Dependency — 2D difficulty space (Pelánek)   n={len(df)}")

    ax_right.hist(y, bins=60, orientation="horizontal",
                  color="#555555", edgecolor="none")
    ax_right.set_xlabel("#", fontsize=8)
    ax_right.tick_params(axis="y", labelleft=False)
    ax_right.grid(True, alpha=0.3)

    fig.savefig(outdir / "ser_vs_dependency.png", dpi=180)
    plt.close(fig)


def fig_ser_vs_dependency_hexbin(df, outdir):
    """Density heatmap backup view — reveals where the mass is."""
    rng = np.random.default_rng(0)
    jitter = rng.uniform(-0.08, 0.08, size=len(df))
    x = df["ser_rating"].values + jitter
    y = df["dependency"].values

    fig, ax = plt.subplots(figsize=(8, 6))
    hb = ax.hexbin(x, y, gridsize=60, bins="log", cmap="viridis", mincnt=1)
    cb = fig.colorbar(hb, ax=ax)
    cb.set_label("log10(# puzzles)")
    ax.set_xlabel("SER rating")
    ax.set_ylabel("Dependency")
    ax.set_xlim(0.5, 5.5)
    ax.set_title(f"SER × Dependency — density (n={len(df)})")
    ax.grid(True, alpha=0.25)
    ax.axvspan(4.1, 4.9, color="#d0d0d0", alpha=0.5, zorder=0)
    ax.axvline(4.1, color="#555555", linestyle="--", linewidth=1)
    ax.axvline(4.9, color="#555555", linestyle="--", linewidth=1)
    ax.text(4.5, ax.get_ylim()[1] * 0.97,
            "not implemented\n(chains / guessing)",
            ha="center", va="top", fontsize=8, style="italic",
            color="#222222",
            bbox=dict(boxstyle="round,pad=0.3",
                      facecolor="white", edgecolor="#888888", alpha=0.9))
    fig.tight_layout()
    fig.savefig(outdir / "ser_vs_dependency_hexbin.png", dpi=180)
    plt.close(fig)


def fig_boxplots_by_technique(df, outdir):
    labels = [t for t in TECH_ORDER if t in df["hardest_technique"].unique()]
    groups_b = [df.loc[df["hardest_technique"] == t, "bottlenecks"].values
                for t in labels]
    groups_d = [df.loc[df["hardest_technique"] == t, "dependency"].values
                for t in labels]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(13, 5))
    ax1.boxplot(groups_b, tick_labels=labels, showfliers=False)
    ax1.set_title("Bottlenecks by hardest technique")
    ax1.set_ylabel("Bottleneck count")
    plt.setp(ax1.get_xticklabels(), rotation=30, ha="right")
    ax1.grid(True, axis="y", alpha=0.3)

    ax2.boxplot(groups_d, tick_labels=labels, showfliers=False)
    ax2.set_title("Dependency by hardest technique")
    ax2.set_ylabel("Dependency")
    plt.setp(ax2.get_xticklabels(), rotation=30, ha="right")
    ax2.grid(True, axis="y", alpha=0.3)

    fig.tight_layout()
    fig.savefig(outdir / "boxplots_by_technique.png", dpi=150)
    plt.close(fig)


def print_summary(df):
    n = len(df)
    solved = int(df["solved"].sum())
    print(f"Puzzles loaded:   {n}")
    print(f"Solved:           {solved} ({100*solved/n:.1f}%)")
    print(f"SER mean/median:  {df['ser_rating'].mean():.2f} / "
          f"{df['ser_rating'].median():.2f}")
    print(f"SER max:          {df['ser_rating'].max():.2f}")
    print(f"Bottlenecks mean: {df['bottlenecks'].mean():.2f}")
    print(f"Dependency mean:  {df['dependency'].mean():.3f}")
    print()
    print("Hardest technique distribution:")
    for t, c in df["hardest_technique"].value_counts().items():
        print(f"  {t:<24s} {c:6d}  ({100*c/n:5.1f}%)")


def main():
    ap = argparse.ArgumentParser(description="Visualize Difficulty Rater output")
    ap.add_argument("csv", nargs="?", default="results.csv",
                    help="path to results CSV (default: results.csv)")
    ap.add_argument("-o", "--outdir", default="plots",
                    help="output directory for PNGs (default: plots)")
    args = ap.parse_args()

    csv_path = Path(args.csv)
    if not csv_path.exists():
        print(f"error: {csv_path} not found", file=sys.stderr)
        sys.exit(1)

    outdir = Path(args.outdir)
    outdir.mkdir(parents=True, exist_ok=True)

    df = load(csv_path)
    print_summary(df)
    print()

    fig_ser_hist(df, outdir)
    fig_technique_bars(df, outdir)
    fig_bottleneck_hist(df, outdir)
    fig_dependency_hist(df, outdir)
    fig_ser_vs_dependency(df, outdir)
    fig_ser_vs_dependency_hexbin(df, outdir)
    fig_boxplots_by_technique(df, outdir)

    print(f"Plots written to: {outdir.resolve()}")


if __name__ == "__main__":
    main()
