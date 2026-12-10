# Parallel High Pass Filter (HPF)

A C++ implementation of a **Parallel High Pass Filter** using Sequential execution, OpenMP, and MPI, with an additional adjustable-threshold edge detection feature.

## Project Overview

* **Course:** High Performance Computing (HPC)
* **Team:** 28
* **Team Size:** 6
* **Language:** C++
* **IDE:** Visual Studio
* **Image Processing Library:** OpenCV
* **Parallel Technologies:** OpenMP and Microsoft MPI (MS-MPI)

The project applies a high-pass convolution filter to grayscale images to enhance edges, fine details, and high-frequency components.

The application will provide three implementations:

1. **Sequential:** Standard single-threaded implementation.
2. **OpenMP:** Shared-memory parallel implementation.
3. **MPI:** Distributed-memory parallel implementation.

All three implementations must support dynamic input image dimensions and configurable thread or process counts.

## High Pass Filter

The assigned HPF uses the following 3×3 convolution kernel:

$$K = \begin{bmatrix} 0 & -1 & 0 \\ -1 & 4 & -1 \\ 0 & -1 & 0 \end{bmatrix}$$

For each pixel, the filter calculates a weighted sum of its surrounding pixels using this kernel.

The filter emphasizes intensity changes and edges while suppressing uniform regions.

### Border Handling

The implementation will use one consistent border-handling method across all three versions.

The assignment permits:

* Zero padding
* Border replication

The final choice will be documented here once agreed upon.

## Additional Feature: Adjustable-Threshold Edge Detection

The project extends the original HPF operation with a threshold-based edge detection stage.

After applying the HPF, each filtered pixel is compared against a user-configurable threshold.

**Pixel rule:**

$$Output(x,y) = \begin{cases} 255 & \text{if } \vert{}Filtered(x,y)\vert{} > Threshold \\ 0 & \text{otherwise} \end{cases}$$

The threshold range is **0–255**.

* **Low threshold:** Detects more details and weaker edges.
* **Medium threshold:** Balances fine details and stronger boundaries.
* **High threshold:** Retains stronger edges and removes weaker responses.

This feature extends the existing filter; it does not replace the HPF algorithm.

## Project Structure

```text
ParallelHPF/
│
├── ParallelHPF.sln
├── ParallelHPF.vcxproj
├── README.md
├── .gitignore
├── include/
│   ├── Image.hpp
│   ├── ImageIO.hpp
│   ├── Filter.hpp
│   ├── EdgeDetection.hpp
│   ├── Config.hpp
│   └── Timer.hpp
├── src/
│   ├── common/
│   ├── sequential/
│   ├── openmp/
│   └── mpi/
├── tests/
├── data/
│   ├── input/
│   └── output/
├── benchmarks/
│   └── results/
└── docs/
    ├── architecture.md
    ├── team-tasks.md
    └── report/
```

## Implementation Guidelines

### Common Components

Shared components will handle functionality used by all implementations, such as:

* Image loading and saving.
* Image representation and data handling.
* Configuration and input validation.
* Edge detection threshold logic.
* Execution time measurement.

### Sequential

The sequential implementation processes the image using a single execution thread.

It will serve as the reference implementation for validating the parallel results.

### OpenMP

The OpenMP implementation will distribute independent image-processing work across multiple threads.

The number of threads must be configurable.

### MPI

The MPI implementation will distribute image-processing work across multiple processes.

The number of processes must be configurable. Processes will exchange any required boundary data and combine their results into the final output.

### Important Implementation Rule

The HPF convolution and thresholding computations must be implemented by our own code.

OpenCV may be used for image loading, saving, and grayscale conversion, but the actual filtering operation must not be delegated to OpenCV's built-in filtering functions.

## Build Requirements

The project is developed using:

* Visual Studio with C++ development tools.
* OpenCV for image input/output and grayscale conversion.
* OpenMP for shared-memory parallelism.
* Microsoft MPI (MS-MPI) for distributed-memory parallelism.

Dependency paths and build configurations will be documented after the initial environment setup.

## Testing and Benchmarking

Testing will cover:

* Small, medium, and large input images.
* Different image dimensions.
* Multiple OpenMP thread counts.
* Multiple MPI process counts.
* Different threshold values, including boundary values.
* Correctness comparison between Sequential, OpenMP, and MPI outputs.

### Performance Evaluation

Execution times will be recorded for each implementation.

Where practical, measurements will distinguish between:

1. HPF convolution time.
2. Thresholding time.
3. Total processing time.

The results will be used to calculate speedup and compare parallel performance.

## Running the Application

The intended interface uses a mode argument to select an implementation.

Example commands (the exact command-line interface is still to be implemented):

```bash
# Sequential
ParallelHPF.exe --mode sequential

# OpenMP
ParallelHPF.exe --mode openmp --threads 4

# MPI (Windows MS-MPI)
mpiexec -n 4 ParallelHPF.exe --mode mpi
```

Input image, output location, and threshold options will be added to the final command-line interface.

## Team Workflow

* Each member works on an assigned component or implementation.
* Changes are committed using descriptive Git commit messages.
* Feature branches are used for independent development.
* Changes are integrated into the main branch after review and testing.
* Shared interfaces should be agreed upon before parallel implementations are developed independently.

See `docs/team-tasks.md` for the task distribution.

## Deliverables

* Sequential HPF implementation.
* OpenMP HPF implementation.
* MPI HPF implementation.
* Adjustable-threshold edge detection.
* Source code.
* Input/output demonstrations.
* Correctness and performance evaluation.
* Final project report.

---

**Project Status:** Initial setup and architecture preparation.
