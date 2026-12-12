import csv
import sys
from pathlib import Path

import matplotlib.pyplot as plt


def mark_crossing(ax, sizes, quicksort, insertion, cutoff):
    crossings = [
        i for i in range(1, len(sizes))
        if quicksort[i - 1] >= insertion[i - 1] and quicksort[i] < insertion[i]
    ]
    if not crossings:
        return

    i = min(crossings, key=lambda i: abs(sizes[i - 1] - cutoff))
    before = quicksort[i - 1] - insertion[i - 1]
    after = quicksort[i] - insertion[i]
    fraction = before / (before - after)
    size = sizes[i - 1] + fraction * (sizes[i] - sizes[i - 1])
    time = quicksort[i - 1] + fraction * (quicksort[i] - quicksort[i - 1])
    ax.scatter(size, time, color="tab:red", zorder=3, label="Crossover")


def plot_million(row):
    cutoff = row["threshold"]
    labels = ["std::sort", "QuickSort\n(no insertion sort)",
              f"Modified QuickSort\n(cutoff {cutoff})"]
    columns = ["std_sort_ns", "basic_quicksort_ns", "quicksort_ns"]
    times_ms = [float(row[column]) / 1_000_000 for column in columns]

    figure, ax = plt.subplots(figsize=(8, 5), layout="constrained")
    figure.canvas.manager.set_window_title("Sorting comparison - 1,000,000 elements")
    ax.set(title="1,000,000 random integers", ylabel="Median time (ms)")
    if row.get("context"):
        figure.suptitle(row["context"], fontsize=10)
    bars = ax.bar(labels, times_ms, color=["tab:gray", "tab:blue", "tab:green"])
    ax.bar_label(bars, fmt="%.1f", padding=3)
    ax.set_ylim(0, max(times_ms) * 1.16)
    ax.grid(axis="y", alpha=0.23)
    ax.set_axisbelow(True)




def main():
    if len(sys.argv) > 2:
        raise SystemExit("Usage: python plot_benchmark.py [benchmark.csv]")
    path = Path(sys.argv[1]) if len(sys.argv) == 2 else Path("benchmark.csv")
    with path.open(newline="", encoding="utf-8") as stream:
        measurements = list(csv.DictReader(stream))
    rows = [row for row in measurements if row["insertion_ns"]]
    if not rows:
        raise SystemExit("Run the benchmark to collect cutoff measurements.")

    cutoff = int(rows[0]["threshold"])
    context = rows[0].get("context", "")
    shown = [row for row in rows if int(row["size"]) <= max(64, 2 * cutoff)]
    sizes = [int(row["size"]) for row in shown]
    quicksort = [float(row["quicksort_ns"]) / 1_000 for row in shown]
    insertion = [float(row["insertion_ns"]) / 1_000 for row in shown]

    figure, ax = plt.subplots(figsize=(8, 5), layout="constrained")
    figure.canvas.manager.set_window_title("QuickSort cutoff")
    ax.set_title("QuickSort vs insertion sort")
    if context:
        figure.suptitle(context, fontsize=10)
    ax.plot(sizes, quicksort, "-o", markersize=3, label="QuickSort")
    ax.plot(sizes, insertion, "-o", markersize=3, label="Insertion sort")
    ax.axvline(cutoff, color="gray", linestyle="--", label=f"Cutoff: {cutoff}")
    mark_crossing(ax, sizes, quicksort, insertion, cutoff)

    ax.set(xlabel="Reverse-sorted array size n", ylabel="Time per array (µs)")
    ax.set_xticks(sorted(set(ax.get_xticks()) | {cutoff}))
    ax.set_xlim(sizes[0], sizes[-1])
    ax.set_ylim(bottom=0)
    ax.grid(True, alpha=0.23)
    ax.legend()
    comparison = next((row for row in measurements if row.get("std_sort_ns")), None)
    if comparison:
        plot_million(comparison)
    plt.show()


if __name__ == "__main__":
    main()
