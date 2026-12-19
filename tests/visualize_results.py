from pathlib import Path

import numpy as np
import matplotlib.pyplot as plt
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

INPUT = ROOT / "data" / "input" / "testing"
REFERENCE = ROOT / "data" / "output" / "testing" / "reference"
OUTPUT = ROOT / "data" / "output" / "testing" / "visualizations"

OUTPUT.mkdir(parents=True, exist_ok=True)

IMAGES = [
    "small_5x7.png",
    "checkerboard_256x256.png",
    "gradient_513x257.png",
    "medium_1920x1080.png"
]

THRESHOLDS = [0, 1, 128, 254, 255]


for image_name in IMAGES:

    stem = Path(image_name).stem

    original = np.asarray(
        Image.open(INPUT / image_name).convert("L")
    )

    hpf = np.fromfile(
        REFERENCE / f"{stem}_hpf.bin",
        dtype="<i4"
    ).reshape(original.shape)

    fig, axes = plt.subplots(
        2, 4,
        figsize=(16, 8),
        layout="constrained"
    )

    axes = axes.flatten()

    fig.suptitle(
        f"Reference HPF and Threshold Results - {image_name}",
        fontsize=16,
        fontweight="bold"
    )

    # Original image
    axes[0].imshow(
        original,
        cmap="gray",
        vmin=0,
        vmax=255
    )

    axes[0].set_title("Original Image")

    # Signed HPF response
    response = axes[1].imshow(
        hpf,
        cmap="seismic",
        vmin=-1020,
        vmax=1020
    )

    axes[1].set_title("Signed HPF Response")

    fig.colorbar(
        response,
        ax=axes[1],
        shrink=0.7
    )

    # Threshold results
    for index, threshold in enumerate(THRESHOLDS):

        edge = np.asarray(
            Image.open(
                REFERENCE / f"{stem}_t{threshold}.png"
            ).convert("L")
        )

        axes[index + 2].imshow(
            edge,
            cmap="gray",
            vmin=0,
            vmax=255
        )

        axes[index + 2].set_title(
            f"Threshold = {threshold}"
        )

    for axis in axes:
        axis.axis("off")

    filename = OUTPUT / f"{stem}_comparison.png"

    fig.savefig(filename, dpi=300)
    plt.close(fig)

    print(f"Created: {filename.name}")


print("\nReference visualizations completed successfully!")