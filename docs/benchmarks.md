# Poisson solver verification

The benchmark solves Δp = −2π² sin(πx) sin(πy) on the unit square with zero Dirichlet boundaries. Its exact solution is p = sin(πx) sin(πy). This test places the two boundary indices of each axis at 0 and 1, so h = 1/(n−1).

Each solver starts from zero. The stopping criterion is a root-mean-square residual below 10⁻⁸, sampled every ten iterations, with a cap of 25,000. SOR uses ω = 1.85. The error is measured at the interior nodes against the continuous solution, independently of the residual.

| Grid | Jacobi iterations | Gauss–Seidel iterations | SOR iterations | RMS solution error, all three |
| --- | ---: | ---: | ---: | ---: |
| 17 × 17 | 1,080 | 540 | 140 | 1.717 × 10⁻³ |
| 33 × 33 | 4,300 | 2,150 | 150 | 4.147 × 10⁻⁴ |
| 65 × 65 | 17,200 | 8,600 | 640 | 1.020 × 10⁻⁴ |

The successive error ratios are about 4.14 and 4.07. Each is consistent with the expected second-order accuracy of the discrete Laplacian. This is a smooth, single-mode test. Iteration counts depend on the input and relaxation parameter. They are not timing measurements.

From the repository root, after the CPU build in the [README](../README.md):

```bash
./build/vortex2d_poisson_benchmark > benchmark.csv
```

Compare with [the recorded run](poisson.csv). The executable fails if any solver misses the tolerance, the RMS error exceeds the bound, or a refinement ratio falls outside 3.8–4.4. CTest runs this check when both examples and tests are enabled.

## Scope of verification

The stability cases run in a separate test executable. They constrain the maximum speed and Courant number, check upstream flow and enforce a stationary obstacle. The full flow field still needs comparison against an independent cavity or wake benchmark.
