import argparse
import csv
import subprocess
import sys

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

INPUT = ROOT / "data" / "input" / "testing"
OUTPUT = ROOT / "data" / "output" / "testing" / "actual"

OUTPUT.mkdir(parents=True, exist_ok=True)

parser = argparse.ArgumentParser()

parser.add_argument("--exe", required=True)

parser.add_argument("--counts", nargs="+", type=int,
                    default=[1, 2, 4, 8])

parser.add_argument("--thresholds", nargs="+", type=int,
                    choices=range(256),
                    default=[0, 1, 128, 254, 255])

parser.add_argument("--images", nargs="+")

parser.add_argument("--hpf-flag", default="--hpf-output")

args = parser.parse_args()

EXE = Path(args.exe).resolve()

if not EXE.is_file():
    raise FileNotFoundError(f"Executable not found: {EXE}")

if any(count < 1 for count in args.counts):
    raise ValueError("Counts must be positive")

images = args.images or sorted(
    path.name for path in INPUT.glob("*.png")
)

configurations = [("sequential", 1)]

configurations += [
    ("openmp", count) for count in args.counts
]

configurations += [
    ("mpi", count) for count in args.counts
]

passed = 0
failed = 0


def run_test(image, threshold, mode, count):

    edge_path = OUTPUT / "edge.png"
    hpf_path = OUTPUT / "hpf.bin"

    # Remove previous outputs to prevent false passes
    edge_path.unlink(missing_ok=True)
    hpf_path.unlink(missing_ok=True)

    command = [
        str(EXE),
        "--mode", mode,
        "--input", str(INPUT / image),
        "--output", str(edge_path),
        "--threshold", str(threshold),
        args.hpf_flag, str(hpf_path)
    ]

    if mode == "openmp":
        command += ["--threads", str(count)]

    elif mode == "mpi":
        command = ["mpiexec", "-n", str(count)] + command

    try:

        subprocess.run(
            command,
            cwd=ROOT,
            capture_output=True,
            text=True,
            check=True,
            timeout=180
        )

        if not edge_path.is_file() or not hpf_path.is_file():
            return False, "Missing output files"

        comparison = subprocess.run(
            [
                sys.executable,
                str(ROOT / "tests" / "compare_results.py"),
                "--image", image,
                "--threshold", str(threshold),
                "--hpf", str(hpf_path),
                "--edge", str(edge_path)
            ],
            cwd=ROOT,
            capture_output=True,
            text=True,
            timeout=180
        )

        details = comparison.stdout + comparison.stderr

        return comparison.returncode == 0, details.strip()

    except subprocess.CalledProcessError as error:

        return False, error.stderr or str(error)

    except (subprocess.TimeoutExpired, OSError) as error:

        return False, str(error)


results_file = OUTPUT / "correctness_results.csv"

with open(results_file, "w", newline="") as file:

    writer = csv.writer(file)

    writer.writerow([
        "image", "threshold", "mode",
        "count", "result", "details"
    ])

    for image in images:

        for threshold in args.thresholds:

            for mode, count in configurations:

                success, details = run_test(
                    image, threshold, mode, count
                )

                status = "PASS" if success else "FAIL"

                if success:
                    passed += 1
                else:
                    failed += 1

                writer.writerow([
                    image, threshold, mode,
                    count, status, details
                ])

                file.flush()

                print(
                    f"{status} | {image} | "
                    f"T={threshold} | {mode} | "
                    f"count={count}"
                )

print("\n===== TEST SUMMARY =====")
print(f"Total:  {passed + failed}")
print(f"Passed: {passed}")
print(f"Failed: {failed}")

print(f"\nResults saved to: {results_file}")

raise SystemExit(1 if failed else 0)