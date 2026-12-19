from pathlib import Path
import numpy as np
from PIL import Image

# Find the project root
ROOT = Path(__file__).resolve().parent.parent

# Directory for testing images
OUTPUT = ROOT / "data" / "input" / "testing"
OUTPUT.mkdir(parents=True, exist_ok=True)

# Fixed seed for reproducible random images
rng = np.random.default_rng(42)


def save_image(name, pixels):
    pixels = np.asarray(pixels, dtype=np.uint8)

    image = Image.fromarray(pixels)
    image.save(OUTPUT / name)

    print(f"Created: {name} ({image.width}x{image.height})")


# 1. Single pixel
save_image("single_pixel.png", [[32]])

# 2. Single row
save_image("single_row.png", [
    [0, 10, 20, 50, 100, 128, 150, 200, 254, 255]
])

# 3. Single column
save_image(
    "single_column.png",
    np.arange(10, dtype=np.uint8).reshape(10, 1) * 25
)

# 4. Small non-square image
save_image(
    "small_5x7.png",
    rng.integers(0, 256, size=(7, 5), dtype=np.uint8)
)

# 5. Black image
save_image(
    "black_8x8.png",
    np.zeros((8, 8), dtype=np.uint8)
)

# 6. White image
save_image(
    "white_8x8.png",
    np.full((8, 8), 255, dtype=np.uint8)
)

# 7. Checkerboard
y, x = np.indices((256, 256))
checkerboard = ((x // 16 + y // 16) % 2) * 255

save_image("checkerboard_256x256.png", checkerboard)

# 8. Non-square gradient
gradient = np.tile(
    np.linspace(0, 255, 513, dtype=np.uint8),
    (257, 1)
)

save_image("gradient_513x257.png", gradient)

# 9. Medium benchmark image
save_image(
    "medium_1920x1080.png",
    rng.integers(0, 256, size=(1080, 1920), dtype=np.uint8)
)

# 10. Large benchmark image
save_image(
    "large_3840x2160.png",
    rng.integers(0, 256, size=(2160, 3840), dtype=np.uint8)
)

# 11. 8K benchmark image
save_image(
    "huge_7680x4320.png",
    rng.integers(0, 256, size=(4320, 7680), dtype=np.uint8)
)

print("\nAll test images generated successfully!")