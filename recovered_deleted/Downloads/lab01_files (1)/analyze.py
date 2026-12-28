#!/usr/bin/env python3
"""
F.CSM306 - Лаборатори ажил №1
Speedup line chart for Assignment A and B
Usage: python3 analyze.py
Requires: results_a.csv and results_b.csv in the same directory
"""

import csv, statistics
from pathlib import Path
from collections import defaultdict

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    import matplotlib.ticker as ticker
    HAS_MPL = True
except ImportError:
    HAS_MPL = False
    print("matplotlib not found – printing tables only.")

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
        for row in csv.DictReader(f):
            row["threads"]    = int(row["threads"])
            row["elapsed_ms"] = float(row["elapsed_ms"])
            rows.append(row)
    return rows

def summarise(rows):
    groups = defaultdict(list)
    for r in rows:
        groups[(r["impl"], r["threads"])].append(r["elapsed_ms"])
    return {k: {"mean": statistics.mean(v), "p95": percentile(v, 95)} for k, v in groups.items()}

def speedup_table(summary):
    serial_mean = summary[("serial", 1)]["mean"]
    table = []
    for (impl, threads), s in sorted(summary.items(), key=lambda x: (x[0][0], x[0][1])):
        sp = serial_mean / s["mean"]
        table.append({"impl": impl, "threads": threads,
                      "mean_ms": s["mean"], "p95_ms": s["p95"],
                      "speedup": sp, "efficiency": sp / threads * 100})
    return table

def print_table(title, table):
    print(f"\n{'='*66}\n  {title}\n{'='*66}")
    print(f"{'impl':<12}{'threads':>8}{'mean_ms':>12}{'p95_ms':>12}{'speedup':>10}{'efficiency':>12}")
    print("-"*66)
    for r in table:
        print(f"{r['impl']:<12}{r['threads']:>8}{r['mean_ms']:>12.3f}"
              f"{r['p95_ms']:>12.3f}{r['speedup']:>10.3f}{r['efficiency']:>11.1f}%")

COLORS  = {"openmp": "#2196F3", "threads": "#FF5722"}
MARKERS = {"openmp": "s",       "threads": "^"}

def plot_speedup(table, title, out_path):
    if not HAS_MPL:
        return
    fig, ax = plt.subplots(figsize=(8, 5))
    ax.set_title(title, fontsize=13, fontweight="bold")

    max_threads = max(r["threads"] for r in table)
    impls = sorted({r["impl"] for r in table if r["impl"] != "serial"})

    for impl in impls:
        pts = sorted((r["threads"], r["speedup"]) for r in table if r["impl"] == impl)
        xs, ys = zip(*pts)
        ax.plot(xs, ys,
                color=COLORS.get(impl, "black"),
                marker=MARKERS.get(impl, "o"),
                linewidth=2, markersize=8, label=impl)

    ideal = list(range(1, max_threads + 1))
    ax.plot(ideal, ideal, linestyle="--", color="#aaaaaa", linewidth=1.2, label="Ideal")

    ax.set_xlabel("Number of Threads", fontsize=11)
    ax.set_ylabel("Speedup",           fontsize=11)
    ax.legend(fontsize=10)
    ax.grid(True, alpha=0.3)
    ax.xaxis.set_major_locator(ticker.MaxNLocator(integer=True))

    plt.tight_layout()
    plt.savefig(out_path, dpi=150, bbox_inches="tight")
    plt.close()
    print(f"Graph saved -> {out_path}")

def process(csv_file, label, graph_name):
    if not Path(csv_file).exists():
        print(f"File not found: {csv_file}"); return
    table = speedup_table(summarise(load_csv(csv_file)))
    print_table(f"Assignment {label}: {csv_file}", table)
    plot_speedup(table, f"Assignment {label} – Speedup vs Threads", graph_name)

process("results_a.csv", "A (Sum)",       "graph_a_speedup.png")
process("results_b.csv", "B (Transform)", "graph_b_speedup.png")
print("\nDone.")
