import argparse
import csv

from pathlib import Path

import matplotlib
matplotlib.use("Agg")

import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent

parser = argparse.ArgumentParser()

parser.add_argument(
    "--input",
    type=Path,
    default=ROOT / "benchmarks" / "temp"
    / "benchmark_summary.csv"
)

parser.add_argument(
    "--output",
    type=Path,
    default=ROOT / "benchmarks" / "temp" / "graphs"
)

args = parser.parse_args()

args.output.mkdir(parents=True, exist_ok=True)

with open(args.input, newline="") as file:
    results = list(csv.DictReader(file))

images = sorted(set(row["image"] for row in results))

colors = {
    "openmp": "#2563eb",
    "mpi": "#ea580c"
}


for image in images:

    rows = [
        row for row in results
        if row["image"] == image
    ]

    sequential = next(
        row for row in rows
        if row["mode"] == "sequential"
    )

    baseline = float(sequential["total_ms"])

    counts = sorted({
        int(row["count"])
        for row in rows
        if row["mode"] != "sequential"
    })

    fig, axes = plt.subplots(
        1, 3,
        figsize=(16, 5),
        layout="constrained"
    )

    fig.suptitle(
        f"Parallel HPF Performance - {image}",
        fontsize=15,
        fontweight="bold"
    )

    for mode in ["openmp", "mpi"]:

        mode_rows = sorted(
            [
                row for row in rows
                if row["mode"] == mode
            ],
            key=lambda row: int(row["count"])
        )

        x = [int(row["count"]) for row in mode_rows]

        times = [
            float(row["total_ms"])
            for row in mode_rows
        ]

        speedup = [
            float(row["speedup"])
            for row in mode_rows
        ]

        efficiency = [
            float(row["efficiency_percent"])
            for row in mode_rows
        ]

        for axis, values in zip(
            axes, [times, speedup, efficiency]
        ):

            axis.plot(
                x,
                values,
                marker="o",
                linewidth=2,
                label=mode.upper(),
                color=colors[mode]
            )

    # Execution time
    axes[0].axhline(
        baseline,
        color="gray",
        linestyle="--",
        label="Sequential"
    )

    axes[0].set_title("Total Execution Time")
    axes[0].set_ylabel("Time (ms)")

    # Speedup
    axes[1].plot(
        counts,
        counts,
        linestyle="--",
        color="gray",
        label="Ideal speedup"
    )

    axes[1].set_title("Parallel Speedup")
    axes[1].set_ylabel("Speedup (x)")

    # Efficiency
    axes[2].axhline(
        100,
        color="gray",
        linestyle="--",
        label="Ideal efficiency"
    )

    axes[2].set_title("Parallel Efficiency")
    axes[2].set_ylabel("Efficiency (%)")

    for axis in axes:

        axis.set_xlabel("Threads / Processes")
        axis.set_xticks(counts)
        axis.grid(True, alpha=0.3)
        axis.legend()

    filename = args.output / f"{Path(image).stem}_performance.png"

    fig.savefig(filename, dpi=300)
    plt.close(fig)

    print(f"Graph saved: {filename}")


print("\nAll performance graphs generated successfully!")