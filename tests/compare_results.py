import argparse
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

REFERENCE = ROOT / "data" / "output" / "testing" / "reference"
INPUT = ROOT / "data" / "input" / "testing"


def compare(expected, actual, name):

    if expected.shape != actual.shape:
        print(f"FAIL: {name} - Different dimensions")
        return False

    differences = np.count_nonzero(expected != actual)

    if differences == 0:
        print(f"PASS: {name} - Exact match")
        return True

    print(f"FAIL: {name} - {differences} different pixels")

    return False


parser = argparse.ArgumentParser()

parser.add_argument("--image", required=True)
parser.add_argument("--threshold", required=True, type=int,
                    choices=range(256))
parser.add_argument("--hpf", required=True)
parser.add_argument("--edge", required=True)

args = parser.parse_args()

stem = Path(args.image).stem

# Get the original dimensions
with Image.open(INPUT / args.image) as image:
    width, height = image.size

# Load expected and actual signed HPF buffers
expected_hpf = np.fromfile(
    REFERENCE / f"{stem}_hpf.bin",
    dtype="<i4"
)

actual_hpf = np.fromfile(
    args.hpf,
    dtype="<i4"
)

# Check signed HPF values
hpf_ok = compare(
    expected_hpf,
    actual_hpf,
    "Signed HPF buffer"
)

if expected_hpf.size != width * height:
    print("FAIL: Invalid reference HPF size")
    hpf_ok = False

# Load expected and actual edge images
expected_edge = np.asarray(
    Image.open(
        REFERENCE / f"{stem}_t{args.threshold}.png"
    ).convert("L")
)

actual_edge = np.asarray(
    Image.open(args.edge).convert("L")
)

# Check threshold results
edge_ok = compare(
    expected_edge,
    actual_edge,
    "Threshold edge map"
)

if hpf_ok and edge_ok:
    print("\nOVERALL RESULT: PASS")
    raise SystemExit(0)

print("\nOVERALL RESULT: FAIL")
raise SystemExit(1)