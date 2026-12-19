import argparse
import csv
import re
import subprocess

from pathlib import Path
from statistics import median

ROOT = Path(__file__).resolve().parent.parent

INPUT = ROOT / "data" / "input" / "testing"
OUTPUT = ROOT / "benchmarks" / "temp"

OUTPUT.mkdir(parents=True, exist_ok=True)

parser = argparse.ArgumentParser()

parser.add_argument("--exe", required=True)
parser.add_argument("--repeats", type=int, default=5)
parser.add_argument("--counts", nargs="+", type=int,
                    default=[1, 2, 4, 8])

args = parser.parse_args()

EXE = Path(args.exe).resolve()

IMAGES = [
    "checkerboard_256x256.png",
    "medium_1920x1080.png",
    "large_3840x2160.png",
    "huge_7680x4320.png"
]

raw_results = []
summary = []


def run_application(mode, count, image):

    output_image = OUTPUT / "benchmark_output.png"

    command = [
        str(EXE),
        "--mode", mode,
        "--input", str(INPUT / image),
        "--output", str(output_image),
        "--threshold", "128"
    ]

    if mode == "openmp":
        command += ["--threads", str(count)]

    elif mode == "mpi":
        command = ["mpiexec", "-n", str(count)] + command

    result = subprocess.run(
        command,
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
        timeout=180
    )

    timing = re.search(
        r"TIMING\s+hpf_ms=(\S+)\s+"
        r"threshold_ms=(\S+)\s+total_ms=(\S+)",
        result.stdout
    )

    if timing is None:
        raise RuntimeError(
            "Timing information not found:\n"
            + result.stdout
        )

    return tuple(float(value) for value in timing.groups())


def benchmark(mode, count, image):

    print(f"\nTesting {image} | {mode} | count={count}")

    # Warm-up run, not included in results
    run_application(mode, count, image)

    measurements = []

    for run in range(1, args.repeats + 1):

        hpf, threshold, total = run_application(
            mode, count, image
        )

        measurements.append((hpf, threshold, total))

        raw_results.append([
            image, mode, count, run,
            hpf, threshold, total
        ])

        print(f"Run {run}: {total:.6f} ms")

    return [
        median([row[i] for row in measurements])
        for i in range(3)
    ]


def add_summary(image, mode, count, times, baseline):

    hpf, threshold, total = times

    if total <= 0:
        raise ValueError("Invalid total execution time")

    speedup = baseline / total
    efficiency = (speedup / count) * 100

    summary.append([
        image, mode, count,
        hpf, threshold, total,
        speedup, efficiency
    ])


if not EXE.is_file():
    raise FileNotFoundError(f"Executable not found: {EXE}")

if args.repeats < 1 or any(n < 1 for n in args.counts):
    raise ValueError("Repeats and counts must be positive")


for image in IMAGES:

    # Sequential baseline
    seq_times = benchmark("sequential", 1, image)

    baseline = seq_times[2]

    add_summary(
        image, "sequential", 1,
        seq_times, baseline
    )

    # Parallel implementations
    for mode in ["openmp", "mpi"]:

        for count in args.counts:

            times = benchmark(mode, count, image)

            add_summary(
                image, mode, count,
                times, baseline
            )


# Save individual measurements
with open(OUTPUT / "raw_timings.csv", "w", newline="") as file:

    writer = csv.writer(file)

    writer.writerow([
        "image", "mode", "count", "run",
        "hpf_ms", "threshold_ms", "total_ms"
    ])

    writer.writerows(raw_results)


# Save median timings and performance calculations
with open(OUTPUT / "benchmark_summary.csv", "w", newline="") as file:

    writer = csv.writer(file)

    writer.writerow([
        "image", "mode", "count",
        "hpf_ms", "threshold_ms", "total_ms",
        "speedup", "efficiency_percent"
    ])

    writer.writerows(summary)


print("\nBenchmark completed successfully!")
print(f"Results saved in: {OUTPUT}")