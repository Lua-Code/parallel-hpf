# Team Tasks & Responsibilities

**Project:** Parallel High Pass Filter (HPF)  
**Team:** 28  
**Team Size:** 6  
**Language:** C++

## 1. Team Responsibilities

### Member 1 — Project Integration & Architecture
**Primary responsibility:** Overall project structure and integration.

Tasks:
- Maintain the Visual Studio solution and project configuration.
- Define shared function interfaces and data structures with the team.
- Integrate the Sequential, OpenMP, and MPI implementations.
- Review pull requests and resolve integration conflicts.
- Ensure all implementations follow the same HPF and edge-detection logic.

Deliverables:
- Working integrated application.
- Consistent interfaces across implementations.
- Final integration and build verification.

### Member 2 — Sequential Implementation
**Primary responsibility:** Sequential HPF implementation.

Tasks:
- Implement the HPF convolution using the assigned 3×3 kernel.
- Handle image boundaries consistently.
- Implement sequential threshold-based edge detection.
- Ensure support for different image dimensions.
- Validate output against manually calculated examples.

Deliverables:
- Sequential HPF implementation.
- Sequential edge detection implementation.
- Test results and correctness reference outputs.

### Member 3 — OpenMP Implementation
**Primary responsibility:** Shared-memory parallelization.

Tasks:
- Implement HPF using OpenMP.
- Distribute image-processing work across multiple threads.
- Support configurable thread counts.
- Parallelize threshold-based edge detection.
- Validate output against the Sequential implementation.
- Measure execution time for different thread counts.

Deliverables:
- OpenMP HPF implementation.
- OpenMP thresholding implementation.
- Correctness and performance results.

### Member 4 — MPI Implementation
**Primary responsibility:** Distributed-memory parallelization.

Tasks:
- Implement HPF using MPI.
- Divide image rows among available processes.
- Implement required halo/boundary row exchange.
- Gather processed image data into the final output.
- Support configurable process counts.
- Implement distributed thresholding.
- Validate output against the Sequential implementation.

Deliverables:
- MPI HPF implementation.
- MPI thresholding implementation.
- Correctness and performance results.

### Member 5 — Image I/O & Application Interface
**Primary responsibility:** Input, output, and application configuration.

Tasks:
- Implement image loading using OpenCV.
- Convert input images to grayscale.
- Implement output image saving.
- Handle command-line arguments, including:
  - Input image path.
  - Output image path.
  - Execution mode.
  - Thread count.
  - Threshold value.
- Validate user input and report errors clearly.
- Coordinate shared image and configuration interfaces with Member 1.

Deliverables:
- Image I/O functionality.
- Command-line argument handling.
- Input validation.

### Member 6 — Testing, Benchmarking & Documentation
**Primary responsibility:** Verification and project evaluation.

Tasks:
- Prepare test images of different dimensions.
- Test all three implementations.
- Compare outputs for correctness.
- Test multiple threshold values.
- Benchmark different thread and process counts.
- Calculate speedup and document performance results.
- Prepare screenshots and assist with the final report.

Deliverables:
- Test cases and correctness results.
- Benchmark tables and graphs.
- Performance analysis.
- Report material and screenshots.

---

## 2. Shared Development Rules

### Code Ownership

Each member should primarily modify their assigned files.

| Area | Owner |
|---|---|
| Project structure and integration | Member 1 |
| Sequential implementation | Member 2 |
| OpenMP implementation | Member 3 |
| MPI implementation | Member 4 |
| Image I/O and CLI | Member 5 |
| Testing and benchmarking | Member 6 |

Shared interfaces must be agreed upon before implementation begins.

### Git Workflow

Use the following branches:

```text
main
├── feature/integration
├── feature/sequential
├── feature/openmp
├── feature/mpi
├── feature/image-io
└── feature/testing
```

Rules:
- Do not commit unfinished or untested code directly to `main`.
- Commit frequently with descriptive messages.
- Use pull requests to merge completed work.
- Test the integrated application after merging.
- Avoid modifying another member's files without coordination.

### Important Technical Rules

1. All implementations must use the same HPF kernel.
2. All implementations must use the same border-handling method.
3. Thresholding must use the absolute value of the raw signed HPF response.
4. Do not clamp or normalize the HPF result before thresholding.
5. Threshold values must be within the range 0–255.
6. OpenCV must not perform the actual HPF convolution.
7. All implementations must support dynamic image dimensions.
8. OpenMP thread counts and MPI process counts must be configurable.
9. Parallel outputs must match the Sequential output.

---

## 3. Development Milestones

| Milestone | Expected result |
|---|---|
| M1 — Setup | Repository, solution, dependencies, shared interfaces |
| M2 — Sequential | Working reference HPF and thresholding |
| M3 — Parallelization | Working OpenMP and MPI implementations |
| M4 — Integration | All modes accessible through the application |
| M5 — Testing | Correctness across image sizes and configurations |
| M6 — Benchmarking | Timing results, speedup calculations, graphs |
| M7 — Submission | Final report, screenshots, and source code |

**Submission deadline: 19 December 2026, 11:59 PM.**

The team should prioritize a working, correct implementation of all three required modes before spending time on optional improvements.

---

## 4. Completion Checklist

### Project Setup
- [ ] Visual Studio solution builds successfully.
- [ ] OpenCV configured.
- [ ] OpenMP configured.
- [ ] MS-MPI configured.
- [ ] Shared interfaces agreed upon.

### Implementations
- [ ] Sequential HPF completed.
- [ ] Sequential thresholding completed.
- [ ] OpenMP HPF completed.
- [ ] OpenMP thresholding completed.
- [ ] MPI HPF completed.
- [ ] MPI thresholding completed.

### Integration & Testing
- [ ] Image loading and saving work.
- [ ] Command-line arguments work.
- [ ] Different image dimensions tested.
- [ ] Multiple thread counts tested.
- [ ] Multiple process counts tested.
- [ ] Different thresholds tested.
- [ ] All implementations produce matching results.

### Final Submission
- [ ] Benchmark results collected.
- [ ] Speedup calculated.
- [ ] Performance graphs prepared.
- [ ] Screenshots collected.
- [ ] Report completed.
- [ ] Final repository checked.

---

## 5. Coordination

- Agree on shared interfaces before parallel implementation begins.
- Each member should provide regular progress updates.
- Raise integration problems early rather than waiting until the end.
- Keep the main branch buildable.
- Reserve time for final testing and report preparation.

**The goal is to have three independently working implementations that integrate into one application, with reliable correctness and measurable performance.**