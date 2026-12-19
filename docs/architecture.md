# System Architecture

* **Project:** Parallel High Pass Filter (HPF)
* **Team:** 28
* **Language:** C++
* **Framework:** OpenCV, OpenMP, MS-MPI

---

## 1. System Overview

The application implements a High Pass Filter (HPF) using three different execution models:

1. Sequential processing.
2. OpenMP shared-memory parallel processing.
3. MPI distributed-memory parallel processing.

An additional adjustable-threshold edge detection stage is applied to the filtered image. The application uses a single executable, and the user selects the execution mode through command-line arguments.

### Processing Pipeline

```text
              Input Image
                   |
                   v
             Image Loading
               (OpenCV)
                   |
                   v
           Grayscale Conversion
                   |
                   v
             Image Validation
                   |
                   v
          Execution Mode Selection
                   |
          +--------+--------+
          |        |        |
          v        v        v
      Sequential OpenMP    MPI
          |        |        |
          +--------+--------+
                   |
                   v
             HPF Convolution
                   |
                   v
          Signed Filtered Image
                   |
                   v
           Threshold Edge Detection
                   |
                   v
               Edge Map
                   |
                   v
             Image Saving
               (OpenCV)
```

> **Note:** The three execution modes must implement the same mathematical operations and produce equivalent output.

---

## 2. High Pass Filter

The assigned convolution kernel is:

$$K = \begin{bmatrix} 0 & -1 & 0 \\ -1 & 4 & -1 \\ 0 & -1 & 0 \end{bmatrix}$$

For a grayscale image $I$, the filtered output $F$ is calculated as:

$$F(x,y) = 4I(x,y) - I(x-1,y) - I(x+1,y) - I(x,y-1) - I(x,y+1)$$

The filter uses the center pixel and its four direct neighbors.

### Border Handling

* **Official Options:** Zero padding or border replication.
* **Project Decision:** **Zero padding** (pixels outside the image boundaries are treated as having intensity `0`).
* **Consistency:** This method must be used consistently across all three implementations.

### Data Representation

| Data | Representation | Purpose |
| :--- | :--- | :--- |
| **Input image** | `uint8_t` | Grayscale pixel intensities |
| **Filtered image** | `int` | Signed convolution results |
| **Edge map** | `uint8_t` | Binary output values: `0` or `255` |

> **Important:** The filtered image must retain signed values. Do not clamp, normalize, or convert the HPF result to an unsigned 8-bit image before thresholding, as negative filter responses also represent edges.

---

## 3. Adjustable-Threshold Edge Detection

After HPF convolution, a threshold is applied to every filtered pixel. The output is defined as:

$$E(x,y) = \begin{cases} 255 & |F(x,y)| > T \\ 0 & \text{otherwise} \end{cases}$$

Where:
* $F(x,y)$ is the signed filtered response.
* $T$ is the user-selected threshold.
* $E(x,y)$ is the resulting edge pixel.

### Threshold Configuration

The threshold $T$ must be an integer between `0` and `255`, inclusive.

| Threshold | Expected Behavior |
| :--- | :--- |
| **Low** | More weak and strong edges detected |
| **Medium** | Balanced edge detection |
| **High** | Only stronger responses retained |

Thresholding is independent for every pixel, making it suitable for parallel execution.

---

## 4. Software Architecture

The application is divided into three logical layers.

### 4.1 Common Layer

Contains functionality shared by all execution modes.

**Responsibilities:**
* Image data representation.
* Image loading.
* Grayscale conversion.
* Image saving.
* Command-line parsing and input validation.
* Execution time measurement.

OpenCV is used only here, for loading, grayscale conversion, and saving.

### 4.2 Processing Layer

Contains one implementation of the HPF and threshold stages per execution mode. All three follow the same kernel, zero padding, signed `int` output, and strict `>` comparison.

| Mode | Location | Approach |
| :--- | :--- | :--- |
| **Sequential** | `src/sequential/` | Single-threaded loop over all pixels; the reference for correctness |
| **OpenMP** | `src/openmp/` | Work is split among threads; the input is read-only and each thread writes only its own output pixels |
| **MPI** | `src/mpi/` | Rows are split among processes, with one halo row exchanged between neighbours |

**MPI design:**
* `MPI_Scatterv` and `MPI_Gatherv` handle heights that do not divide evenly among processes.
* Each process thresholds its own rows before the edge map is gathered.
* Processes without rows (more processes than rows) stay idle but still take part in collective calls.

### 4.3 Application Layer

Contains the program entry point. It reads the configuration, loads the image, runs the selected mode, and saves the result.

* The mode is selected with `--mode sequential|openmp|mpi`.
* The thread count is set with `--threads`; the process count is set with `mpiexec -n`.
* MPI is initialized only in MPI mode, so the other modes run without `mpiexec`.
* In MPI mode, only the root process writes output.

---

## 5. Correctness

OpenMP and MPI must match Sequential exactly, for both the signed filtered image and the edge map.
