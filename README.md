# Parallel High Pass Filter (HPF)

A C++ program that applies a 3×3 high pass filter to an image and then detects edges with an adjustable threshold. One executable runs the same algorithm in three ways: **Sequential**, **OpenMP** (threads), and **MPI** (processes).

**Course:** High Performance Computing, Fall 2026 · **Team:** 28 · **Project:** #2

**Status:** complete. All three modes give identical results: 495 of 495 checks passed against an independent NumPy reference.

## Contents

- [How it works](#how-it-works)
- [Setup and build](#setup-and-build)
- [Running the program](#running-the-program)
- [Demo](#demo)
- [Testing](#testing)
- [Benchmarks](#benchmarks)
- [Project structure](#project-structure)

## How it works

1. Load the image and convert it to grayscale (OpenCV).
2. Apply the high pass filter. Flat areas give values near 0; edges give large positive or negative values.
3. Mark a pixel as an edge if its filter value is stronger than the threshold.
4. Save the edge map and print the timings.

The filtering and thresholding are our own code. OpenCV is used only for loading, saving, and grayscale conversion.

### Filter

$$K = \begin{bmatrix} 0 & -1 & 0 \\ -1 & 4 & -1 \\ 0 & -1 & 0 \end{bmatrix}$$

Pixels outside the image count as `0` (zero padding). Results are kept as signed integers from -1020 to 1020, so negative responses are not lost.

### Threshold edge detection (additional feature)

$$Output(x,y) = \begin{cases} 255 & \text{if } \vert{}Filtered(x,y)\vert{} > Threshold \\ 0 & \text{otherwise} \end{cases}$$

The threshold is a whole number from 0 to 255. A low value keeps weak edges and fine detail; a high value keeps only strong edges.

### The three modes

| Mode | How the work is divided |
| --- | --- |
| Sequential | One thread processes every row. This is the baseline for speedup. |
| OpenMP | Threads share the image, and each processes its own block of rows. |
| MPI | Rank 0 sends each process a block of rows, neighbours exchange their border rows, each process filters and thresholds its block, and rank 0 collects the edge map. |

## Setup and build

Requires 64-bit Windows.

1. Install **Visual Studio 2022** with the **Desktop development with C++** workload.
2. Install **MS-MPI**: both `msmpisetup.exe` (runtime) and `msmpisdk.msi` (SDK).
3. Download **OpenCV** for Windows and extract it, for example to `C:\opencv`. The project defaults to 4.10.0 and has also been tested with 5.1.0.
4. Set `OPENCV_DIR` to the `vc16` folder:

   ```powershell
   setx OPENCV_DIR "C:\opencv\build\x64\vc16"
   ```

   For any version other than 4.10.0, also set `OpenCVVersion` to the number in the library name. For example, for `opencv_world510.lib`:

   ```powershell
   setx OpenCVVersion 510
   ```

5. Restart Visual Studio, open `ParallelHPF.sln`, select **Release | x64**, and build.

The program is created at `x64\Release\ParallelHPF.exe`.

The demo, test, and benchmark scripts also need **Python 3** with these packages:

```powershell
pip install numpy pillow matplotlib
```

## Running the program

Run these commands in PowerShell from the repository root:

```powershell
# Sequential
x64\Release\ParallelHPF.exe --mode sequential --input data/input/photo.png --output data/output/seq.png --threshold 20

# OpenMP with 6 threads
x64\Release\ParallelHPF.exe --mode openmp --threads 6 --input data/input/photo.png --output data/output/omp.png --threshold 20

# MPI with 4 processes
mpiexec -n 4 x64\Release\ParallelHPF.exe --mode mpi --input data/input/photo.png --output data/output/mpi.png --threshold 20
```

| Option | Meaning |
| --- | --- |
| `--mode` | `sequential`, `openmp`, or `mpi` (required) |
| `--input` | Input image of any size; colour images are converted to grayscale (required) |
| `--output` | Edge map, `.png` or `.bmp` (required) |
| `--threshold` | `0` to `255`, default `100` |
| `--threads` | OpenMP thread count; default is all available threads |
| `--hpf-image` | Optional viewable filter result, `.png` or `.bmp`; mid-grey means no response |
| `--hpf-output` | Optional raw filter values (signed 32-bit integers), used by the tests |
| `--help` | Show the usage text (use it on its own) |

The output folder must already exist. The MPI process count is set with `mpiexec -n`.

To confirm that the three outputs are identical, compare their hashes:

```powershell
Get-FileHash data/output/seq.png, data/output/omp.png, data/output/mpi.png
```

### Timing output

Each run prints its times in milliseconds:

```text
TIMING hpf_ms=... threshold_ms=... total_ms=...
```

MPI mode prints a second line with its communication times:

```text
MPI scatter_ms=... halo_ms=... gather_ms=...
```

Timings exclude loading, saving, and allocating the result buffers. In MPI mode, `total_ms` includes communication, and each value is the slowest process's time.

## Demo

```powershell
python demo/run_demo.py
```

This runs the photographs in `data/input/demo` through all three modes, checks that the results match, and opens a page with the pictures, a threshold slider, and the timings. The page is saved as `data/output/demo/index.html`.

```powershell
python demo/run_demo.py my_photo.jpg                  # use your own picture
python demo/run_demo.py --threads 8 --processes 6     # change the worker counts
```

## Testing

The test images and expected results are not stored in Git. **Create them once after cloning:**

```powershell
python tests/generate_test_images.py    # 11 images, from 1x1 to 7680x4320
python tests/reference_hpf.py           # expected results, calculated with NumPy
```

Then run the tests:

```powershell
# Quick check: 18 tests
python tests/run_tests.py --exe x64/Release/ParallelHPF.exe --images small_5x7.png gradient_513x257.png --thresholds 128

# Full suite: 495 tests
python tests/run_tests.py --exe x64/Release/ParallelHPF.exe
```

The full suite covers 11 images, 5 thresholds (0, 1, 128, 254, 255), Sequential, and OpenMP and MPI with 1, 2, 4, and 8 workers. Every filter value and edge pixel must match exactly.

Results are saved to `data/output/testing/actual/correctness_results.csv`. If a test fails, its `details` column gives the reason. "Could not open input image" means the test images have not been created yet.

## Benchmarks

Best speedup over Sequential for each image size (median of 9 runs, threshold 128):

| Image | Sequential | Best OpenMP | Best MPI |
| --- | --- | --- | --- |
| 256×256 | 0.09 ms | 0.92x (1 thread) | 0.81x (2 processes) |
| 1920×1080 | 2.79 ms | 2.51x (4 threads) | 1.83x (4 processes) |
| 3840×2160 | 12.24 ms | 2.48x (6 threads) | 1.71x (4 processes) |
| 7680×4320 | 44.55 ms | 2.63x (6 threads) | 1.70x (4 processes) |

Measured on an AMD Ryzen 5 5600X (6 cores, 12 threads) with 16 GB of RAM and Windows 11, using the Release build and OpenCV 4.10.0.

- Small images do not benefit, because starting threads or sending data costs more than the filtering itself.
- OpenMP is faster than MPI on one machine, because threads share the image while MPI has to copy it to and from each process.

![Performance on the 7680x4320 image](benchmarks/results/graphs/huge_7680x4320_performance.png)

The full results and graphs are in [`benchmarks/results`](benchmarks/results). To measure again, create the test images first (see [Testing](#testing)), then run:

```powershell
python benchmarks/run_benchmarks.py --exe x64/Release/ParallelHPF.exe --repeats 9 --counts 1 2 4 6 8 12
python benchmarks/plot_results.py
```

New results go to `benchmarks/temp`, so the published ones are not overwritten.

## Project structure

```text
parallel-hpf/
├── ParallelHPF.sln, ParallelHPF.vcxproj
├── include/                  Shared headers: Config, Image, ImageIO, Timer
├── src/
│   ├── main.cpp              Reads the options, runs the chosen mode, saves the results
│   ├── common/               Command-line options and image loading/saving
│   ├── sequential/           Sequential filter and threshold
│   ├── openmp/               OpenMP filter and threshold
│   └── mpi/                  Row distribution, border exchange, filter, and gather
├── data/
│   ├── input/photo.png       Sample photograph
│   ├── input/demo/           Photographs for the demo
│   ├── input/testing/        Generated test images (not in Git)
│   ├── output/               Program, demo, and test output
│   └── reference/sequential/ Stored reference results for the small test images
├── demo/run_demo.py          Demo with real photographs
├── tests/                    Image generator, NumPy reference, and test runner
├── benchmarks/               Benchmark runner, graph script, and published results
└── docs/                     Architecture and team tasks
```

See [`docs/architecture.md`](docs/architecture.md) for the design and [`docs/team_tasks.md`](docs/team_tasks.md) for the task distribution.
