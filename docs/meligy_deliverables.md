# Meligy: Image I/O and command line

## What I did

My part connects the image files and the program options to the filter. OpenCV reads the input as grayscale and saves the final edge image. The command line tells the program which mode to run, where the input and output files are, and which threshold to use.

The image is stored as a simple list of pixel values with a width and height. That keeps the data easy for the Sequential, OpenMP, and MPI code to use.

## How to run

```text
ParallelHPF.exe --mode sequential --input data/input/img.png --output data/output/seq.png --threshold 100
ParallelHPF.exe --mode openmp --threads 4 --input data/input/img.png --output data/output/omp.png --threshold 100
mpiexec -n 4 ParallelHPF.exe --mode mpi --input data/input/img.png --output data/output/mpi.png --threshold 100
```

`--threads` is for OpenMP; without it, all available threads are used. `mpiexec -n` sets how many MPI processes to start. The threshold must be from 0 to 255. The output file must be `.png` or `.bmp`, because JPEG would change the edge values.

`--hpf-output <file>` is optional. It names the file for the raw signed HPF values, which the correctness tests use.

## Short presentation

“I worked on image input/output and the command line. My code loads an image in grayscale, checks the selected mode and threshold, then saves the edge image. OpenCV handles loading and saving only; the filter itself is done by our own code.”
