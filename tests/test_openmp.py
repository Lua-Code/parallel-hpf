import ctypes
import csv

import numpy as np

from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

INPUT = ROOT / "data" / "input" / "testing"
REFERENCE = ROOT / "data" / "output" / "testing" / "reference"
OUTPUT = ROOT / "tests" / "output"

dll = ctypes.CDLL(str(OUTPUT / "openmp_test.dll"))

U8 = np.ctypeslib.ndpointer(
    dtype=np.uint8,
    flags="C_CONTIGUOUS"
)

I32 = np.ctypeslib.ndpointer(
    dtype=np.int32,
    flags="C_CONTIGUOUS"
)

dll.test_hpf.argtypes = [
    U8,
    ctypes.c_int,
    ctypes.c_int,
    I32,
    ctypes.c_int
]

dll.test_hpf.restype = ctypes.c_int

dll.test_threshold.argtypes = [
    I32,
    ctypes.c_size_t,
    ctypes.c_int,
    U8,
    ctypes.c_int
]

dll.test_threshold.restype = ctypes.c_int

THREADS = [1, 2, 4, 8]
THRESHOLDS = [0, 1, 128, 254, 255]

passed = 0
failed = 0

with open(
    OUTPUT / "openmp_correctness.csv",
    "w",
    newline=""
) as file:

    writer = csv.writer(file)

    writer.writerow([
        "image",
        "threads",
        "threshold",
        "hpf_match",
        "edge_match",
        "result"
    ])

    for path in sorted(INPUT.glob("*.png")):

        image = np.array(
            Image.open(path).convert("L"),
            dtype=np.uint8
        )

        height, width = image.shape

        pixels = image.flatten()

        expected_hpf = np.fromfile(
            REFERENCE / f"{path.stem}_hpf.bin",
            dtype="<i4"
        )

        for threads in THREADS:

            actual_hpf = np.full(
                pixels.size,
                -99999,
                dtype=np.int32
            )

            success = dll.test_hpf(
                pixels,
                width,
                height,
                actual_hpf,
                threads
            )

            hpf_ok = bool(success) and np.array_equal(
                actual_hpf,
                expected_hpf
            )

            configuration_passed = True

            for threshold in THRESHOLDS:

                actual_edge = np.full(
                    pixels.size,
                    127,
                    dtype=np.uint8
                )

                success = dll.test_threshold(
                    actual_hpf,
                    pixels.size,
                    threshold,
                    actual_edge,
                    threads
                )

                expected_edge = np.array(
                    Image.open(
                        REFERENCE /
                        f"{path.stem}_t{threshold}.png"
                    ).convert("L")
                ).flatten()

                edge_ok = bool(success) and np.array_equal(
                    actual_edge,
                    expected_edge
                )

                if hpf_ok and edge_ok:
                    status = "PASS"
                    passed += 1
                else:
                    status = "FAIL"
                    failed += 1
                    configuration_passed = False

                writer.writerow([
                    path.name,
                    threads,
                    threshold,
                    hpf_ok,
                    edge_ok,
                    status
                ])

            status = "PASS" if configuration_passed else "FAIL"

            print(
                f"{status} | {path.name} | "
                f"Threads={threads} | 5 thresholds"
            )

print("\n===== OPENMP TEST SUMMARY =====")
print(f"Total:  {passed + failed}")
print(f"Passed: {passed}")
print(f"Failed: {failed}")

raise SystemExit(1 if failed else 0)