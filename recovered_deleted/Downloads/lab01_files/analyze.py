#!/usr/bin/env python3
"""
F.CSM306 - Лаборатори ажил №1
Speedup & Efficiency analysis + graphs for Assignment A and B
Usage: python3 analyze.py
Requires: results_a.csv and results_b.csv in the same directory
"""

import csv, sys, os
from pathlib import Path
from collections import defaultdict
import statistics
import math

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    import matplotlib.ticker as ticker
    HAS_MPL = True
except ImportError:
    HAS_MPL = False
    print("matplotlib not found – printing tables only.")

# ─────────────────────────────────────────────
# Helpers
# ─────────────────────────────────────────────
def percentile(data, p):
    s = sorted(data)
    idx  = p / 100 * (len(s) - 1)
    lo   = int(idx)
    hi   = min(lo + 1, len(s) - 1)
    frac = idx - lo
    return s[lo] * (1 - frac) + s[hi] * frac

def load_csv(path):
    rows = []
    with open(path) as f:
        reader = csv.DictReader(f)
        for row in reader:
            row["threads"]    = int(row["threads"])
            row["elapsed_ms"] = float(row["elapsed_ms"])
            row["run_i"]      = int(row["run_i"])
            rows.append(row)
    return rows

def summarise(rows):
    """Group rows by (impl, threads) and compute mean + p95."""
    groups = defaultdict(list)
    for r in rows:
        groups[(r["impl"], r["threads"])].append(r["elapsed_ms"])

    summary = {}
    for (impl, threads), times in groups.items():
        summary[(impl, threads)] = {
            "mean": statistics.mean(times),
            "p95":  percentile(times, 95),
        }
    return summary

def speedup_table(summary):
    """Return list of dicts with speedup + efficiency for each (impl, threads)."""
    serial_mean = summary[("serial", 1)]["mean"]
    table = []
    for (impl, threads), stats in sorted(summary.items(),
                                          key=lambda x: (x[0][0], x[0][1])):
        sp = serial_mean / stats["mean"]
        ef = sp / threads * 100
        table.append({
            "impl":        impl,
            "threads":     threads,
            "mean_ms":     stats["mean"],
            "p95_ms":      stats["p95"],
            "speedup":     sp,
            "efficiency":  ef,
        })
    return table

# ─────────────────────────────────────────────
# Print table
# ─────────────────────────────────────────────
def print_table(title, table):
    print(f"\n{'='*66}")
    print(f"  {title}")
    print(f"{'='*66}")
    print(f"{'impl':<12}{'threads':>8}{'mean_ms':>12}{'p95_ms':>12}{'speedup':>10}{'efficiency':>12}")
    print("-"*66)
    for row in table:
        print(f"{row['impl']:<12}{row['threads']:>8}{row['mean_ms']:>12.3f}"
              f"{row['p95_ms']:>12.3f}{row['speedup']:>10.3f}{row['efficiency']:>11.1f}%")

# ─────────────────────────────────────────────
# Plot
# ─────────────────────────────────────────────
COLORS = {"serial": "#888888", "openmp": "#2196F3", "threads": "#FF5722"}
MARKERS= {"serial": "o",       "openmp": "s",        "threads": "^"}

def plot_speedup(table, title, out_path):
    if not HAS_MPL:
        return
    fig, axes = plt.subplots(1, 2, figsize=(13, 5))
    fig.suptitle(title, fontsize=14, fontweight="bold", y=1.01)

    impls = sorted({r["impl"] for r in table if r["impl"] != "serial"})

    # ── Speedup ──────────────────────────────
    ax = axes[0]
    max_threads = max(r["threads"] for r in table)

    for impl in impls:
        pts = [(r["threads"], r["speedup"])
               for r in table if r["impl"] == impl]
        pts.sort()
        xs, ys = zip(*pts)
        ax.plot(xs, ys,
                color=COLORS.get(impl, "black"),
                marker=MARKERS.get(impl, "o"),
                linewidth=2, markersize=7, label=impl)

    # Ideal line
    ideal_x = list(range(1, max_threads + 1))
    ax.plot(ideal_x, ideal_x,
            linestyle="--", color="#aaa", linewidth=1, label="Ideal")

    ax.set_xlabel("Number of Threads", fontsize=11)
    ax.set_ylabel("Speedup",           fontsize=11)
    ax.set_title("Speedup vs Threads", fontsize=12)
    ax.legend(fontsize=10)
    ax.grid(True, alpha=0.3)
    ax.xaxis.set_major_locator(ticker.MaxNLocator(integer=True))

    # ── Efficiency ───────────────────────────
    ax2 = axes[1]
    for impl in impls:
        pts = [(r["threads"], r["efficiency"])
               for r in table if r["impl"] == impl]
        pts.sort()
        xs, ys = zip(*pts)
        ax2.plot(xs, ys,
                 color=COLORS.get(impl, "black"),
                 marker=MARKERS.get(impl, "o"),
                 linewidth=2, markersize=7, label=impl)

    ax2.axhline(100, linestyle="--", color="#aaa", linewidth=1, label="Ideal (100%)")
    ax2.set_xlabel("Number of Threads", fontsize=11)
    ax2.set_ylabel("Efficiency (%)",    fontsize=11)
    ax2.set_title("Parallel Efficiency vs Threads", fontsize=12)
    ax2.legend(fontsize=10)
    ax2.grid(True, alpha=0.3)
    ax2.xaxis.set_major_locator(ticker.MaxNLocator(integer=True))

    plt.tight_layout()
    plt.savefig(out_path, dpi=150, bbox_inches="tight")
    plt.close()
    print(f"Graph saved -> {out_path}")

# ─────────────────────────────────────────────
# Execution time bar chart
# ─────────────────────────────────────────────
def plot_times(table, title, out_path):
    if not HAS_MPL:
        return
    # Show mean_ms for all (impl, threads) combos
    labels = [f"{r['impl']}\nt={r['threads']}" for r in table]
    values = [r["mean_ms"] for r in table]
    errors = [r["p95_ms"] - r["mean_ms"] for r in table]
    colors = [COLORS.get(r["impl"], "#999") for r in table]

    fig, ax = plt.subplots(figsize=(max(8, len(labels) * 0.9), 5))
    bars = ax.bar(labels, values, color=colors, edgecolor="white",
                  linewidth=0.5, yerr=errors, capsize=4,
                  error_kw={"elinewidth": 1.2, "ecolor": "#333"})

    ax.set_title(title, fontsize=13, fontweight="bold")
    ax.set_ylabel("Mean elapsed time (ms)", fontsize=11)
    ax.grid(True, axis="y", alpha=0.3)

    for bar, val in zip(bars, values):
        ax.text(bar.get_x() + bar.get_width() / 2,
                bar.get_height() + max(values) * 0.01,
                f"{val:.1f}", ha="center", va="bottom", fontsize=8)

    # Legend patches
    import matplotlib.patches as mpatches
    legend_items = [mpatches.Patch(color=COLORS[i], label=i) for i in COLORS]
    ax.legend(handles=legend_items, fontsize=9)

    plt.tight_layout()
    plt.savefig(out_path, dpi=150, bbox_inches="tight")
    plt.close()
    print(f"Graph saved -> {out_path}")

# ─────────────────────────────────────────────
# Main
# ─────────────────────────────────────────────
def process(csv_file, label):
    if not Path(csv_file).exists():
        print(f"File not found: {csv_file}")
        return
    rows   = load_csv(csv_file)
    summ   = summarise(rows)
    table  = speedup_table(summ)
    print_table(f"Assignment {label}: {csv_file}", table)
    plot_speedup(table, f"Assignment {label} – Speedup & Efficiency",
                 f"graph_{label.lower()}_speedup.png")
    plot_times  (table, f"Assignment {label} – Execution Times (Mean ± P95)",
                 f"graph_{label.lower()}_times.png")

process("results_a.csv", "A (Sum)")
process("results_b.csv", "B (Transform)")
print("\nDone.")
