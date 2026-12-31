# ns-cpp — 2D incompressible flow in C++20

This repository contains **vortex2d**, a finite-difference solver for the incompressible Navier–Stokes equations. Run a simulation on the CPU, check the pressure solver against an exact solution, or explore the flow in an optional OpenGL viewer.

![Cylinder flow after 300 steps. White streamlines trace the velocity field on the left. The right panel shows regions of opposite vorticity above and below the cylinder.](docs/flow.png)

The inlet speed is 0.45 in simulation units. The fluid speeds up as it passes the cylinder, and the velocity drops to zero inside the solid mask. The two panels show the same 160 × 80 grid at time 1. [Reproduce the figure from the exported field](docs/gallery.md).

## Build and run

Use CMake 3.24 or newer and a C++20 compiler. Run these commands from the repository root on macOS or Linux.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
./build/vortex2d_cylinder_flow
ctest --test-dir build --output-on-failure
```

The example prints the number of solid cells and the maximum speed after ten steps. The default build includes the CPU solver, examples and tests. CMake looks for Catch2 v3 and downloads version 3.5.4 if needed. To build the solver and examples offline without Catch2, add `-DVORTEX2D_BUILD_TESTS=OFF` to the configure command and skip CTest.

## What the tests show

The pressure benchmark solves a Poisson equation with a known solution on the unit square. **Halving the grid spacing reduced the root-mean-square error by about a factor of four** for Jacobi, Gauss–Seidel and successive over-relaxation (SOR).

| Grid | RMS error for all three methods | Jacobi iterations | Gauss–Seidel iterations | SOR iterations |
| --- | ---: | ---: | ---: | ---: |
| 17 × 17 | 1.717 × 10⁻³ | 1,080 | 540 | 140 |
| 33 × 33 | 4.147 × 10⁻⁴ | 4,300 | 2,150 | 150 |
| 65 × 65 | 1.020 × 10⁻⁴ | 17,200 | 8,600 | 640 |

Run `./build/vortex2d_poisson_benchmark` to print the nine measurements as CSV. The [benchmark notes](docs/benchmarks.md) describe the tolerance, relaxation factor and error bounds. The [recorded run](docs/poisson.csv) includes residuals.

Separate [stability tests](tests/test_external_flow.cpp) run the cylinder and airfoil cases for 1,000 steps each. They check for finite fields, bounded speed and Courant number, small upstream vertical velocity and zero velocity inside the obstacle.

## Optional interactive viewer

The viewer needs an OpenGL 3.3 context, Git and Python 3 with Jinja2 for the GLAD generator. CMake fetches GLFW, GLAD, Dear ImGui and stb. On Ubuntu, install the OpenGL and GLFW development dependencies first with `sudo apt-get install libgl-dev xorg-dev libwayland-dev libxkbcommon-dev wayland-protocols`.

```bash
python3 -m venv .venv
.venv/bin/python -m pip install Jinja2
cmake -S . -B build-gl -DCMAKE_BUILD_TYPE=Release \
  -DVORTEX2D_BUILD_VIEWER=ON -DVORTEX2D_BUILD_TESTS=OFF \
  -DPython_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build build-gl --target vortex2d_viewer --parallel 4
./build-gl/vortex2d_viewer
```

The viewer opens on cylinder flow. Switch to an airfoil, a lid-driven cavity or smoke in the control panel. In the smoke scene, drag the left mouse button to inject dye and momentum. Use **Space** to pause or resume, **N** to advance one step while paused, **R** to reset, **P** to save a PNG in `outputs/screenshots/` and **Esc** to quit.

The CPU examples also run without a display.

```bash
./build/vortex2d_lid_driven_cavity
./build/vortex2d_airfoil_flow
./build/vortex2d_smoke_interactive
./build/vortex2d_scalar_field_image scalar_field.ppm
```

## Method and limits

Each [time step](src/core/Solver.cpp) traces the velocity field backward for semi-Lagrangian advection, applies implicit diffusion, then solves a pressure Poisson equation to reduce divergence. The solver enforces wall and obstacle conditions between stages.

The grid stores pressure and velocity at cell centers. A binary mask approximates curved walls, and the projection can leave local divergence near obstacles. The convergence result applies to the isolated Poisson problem. The flow examples are qualitative and have no independent validation for lift, drag or turbulence.

[Equations](docs/theory.md) · [Discretization](docs/numerical_method.md) · [Boundary conditions](docs/boundary_conditions.md)
