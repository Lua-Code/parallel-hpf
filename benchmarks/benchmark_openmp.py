import ctypes
import csv

from pathlib import Path
from statistics import median

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

dll = ctypes.CDLL(
    str(ROOT / "tests" / "output" / "openmp_test.dll")
)

INPUT = ROOT / "data" / "input" / "testing"
OUTPUT = ROOT / "benchmarks" / "results"

OUTPUT.mkdir(parents=True, exist_ok=True)

U8 = np.ctypeslib.ndpointer(
    dtype=np.uint8,
    flags="C_CONTIGUOUS"
)

I32 = np.ctypeslib.ndpointer(
    dtype=np.int32,
    flags="C_CONTIGUOUS"
)

F64 = np.ctypeslib.ndpointer(
    dtype=np.float64,
    flags="C_CONTIGUOUS"
)

dll.test_timed.argtypes = [
    U8, ctypes.c_int, ctypes.c_int,
    I32, U8, ctypes.c_int,
    ctypes.c_int, F64
]

dll.test_timed.restype = ctypes.c_int

IMAGES = [
    "checkerboard_256x256.png",
    "medium_1920x1080.png",
    "large_3840x2160.png"
]

THREADS = [1, 2, 4, 8]
REPEATS = 5

raw_results = []
summary = []

for name in IMAGES:

    image = np.array(
        Image.open(INPUT / name).convert("L"),
        dtype=np.uint8
    )

    height, width = image.shape

    pixels = image.flatten()

    filtered = np.empty(
        pixels.size, dtype=np.int32
    )

    edges = np.empty(
        pixels.size, dtype=np.uint8
    )

    times = np.empty(3, dtype=np.float64)

    baseline = None

    for threads in THREADS:

        # Warm-up
        if not dll.test_timed(
            pixels, width, height,
            filtered, edges, 128, threads, times
        ):
            raise RuntimeError("Warm-up failed")

        measurements = []

        for run in range(1, REPEATS + 1):

            if not dll.test_timed(
                pixels, width, height,
                filtered, edges, 128, threads, times
            ):
                raise RuntimeError("Benchmark failed")

            measurements.append(times.copy())

            raw_results.append([
                name, threads, run, *times
            ])

        hpf, threshold, total = [
            median([row[i] for row in measurements])
            for i in range(3)
        ]

        if threads == 1:
            baseline = total

        relative_speedup = baseline / total

        efficiency = relative_speedup / threads * 100

        summary.append([
            name, threads, hpf, threshold, total,
            relative_speedup, efficiency
        ])

        print(
            f"{name} | Threads={threads} | "
            f"Total={total:.6f} ms | "
            f"Relative speedup={relative_speedup:.2f}x"
        )


with open(
    OUTPUT / "openmp_raw_timings.csv",
    "w",
    newline=""
) as file:

    writer = csv.writer(file)

    writer.writerow([
        "image", "threads", "run",
        "hpf_ms", "threshold_ms", "total_ms"
    ])

    writer.writerows(raw_results)


with open(
    OUTPUT / "openmp_isolated_summary.csv",
    "w",
    newline=""
) as file:

    writer = csv.writer(file)

    writer.writerow([
        "image", "threads",
        "hpf_ms", "threshold_ms", "total_ms",
        "relative_speedup", "relative_efficiency_percent"
    ])

    writer.writerows(summary)

print("\nOpenMP performance benchmarking completed!")