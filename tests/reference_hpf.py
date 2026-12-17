from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

INPUT = ROOT / "data" / "input" / "testing"
OUTPUT = ROOT / "data" / "output" / "testing" / "reference"

OUTPUT.mkdir(parents=True, exist_ok=True)

THRESHOLDS = [0, 1, 128, 254, 255]


def reference_hpf(image):

    # Convert pixels to signed integers before calculations
    pixels = image.astype(np.int32)

    # Add a one-pixel zero border
    padded = np.pad(
        pixels,
        1,
        mode="constant",
        constant_values=0
    )

    # Apply the required HPF kernel
    result = (
        4 * pixels
        - padded[:-2, 1:-1]
        - padded[2:, 1:-1]
        - padded[1:-1, :-2]
        - padded[1:-1, 2:]
    )

    return result


def threshold_image(hpf, threshold):

    return np.where(
        np.abs(hpf) > threshold,
        255,
        0
    ).astype(np.uint8)


# Verify known mathematical results
assert reference_hpf(np.array([[32]])).item() == 128

assert threshold_image(np.array([[128]]), 128).item() == 0
assert threshold_image(np.array([[-255]]), 254).item() == 255
assert threshold_image(np.array([[-255]]), 255).item() == 0

print("Reference self-tests passed!\n")


for image_path in sorted(INPUT.glob("*.png")):

    image = np.asarray(Image.open(image_path).convert("L"))

    # Generate signed HPF results
    hpf = reference_hpf(image)

    # Save raw signed 32-bit values
    hpf.astype("<i4").tofile(
        OUTPUT / f"{image_path.stem}_hpf.bin"
    )

    # Generate reference edge maps
    for threshold in THRESHOLDS:

        edges = threshold_image(hpf, threshold)

        Image.fromarray(edges).save(
            OUTPUT / f"{image_path.stem}_t{threshold}.png"
        )

    print(
        f"{image_path.name}: "
        f"HPF min={hpf.min()}, "
        f"max={hpf.max()} | "
        f"5 edge maps generated"
    )

print("\nAll reference results generated successfully!")