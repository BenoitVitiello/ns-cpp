# Cylinder flow

![Streamlines over speed and a separate vorticity map](flow.png)

The CPU example exports one row per cell, including the obstacle flag. The figure masks solid cells, shows instantaneous streamlines on the left and uses a symmetric color scale for signed vorticity on the right. Streamlines illustrate the direction of the instantaneous velocity field.

The 2 × 1 domain uses 160 × 80 cells, a uniform inlet speed of 0.45, kinematic viscosity of 0.0025 and a time step of 1/300. The snapshot is taken after 300 steps. Velocities and lengths are in simulation units.

From the repository root, after [building the CPU targets](../README.md):

```bash
./build/vortex2d_flow_snapshot > flow.csv
python3 -m venv .venv
.venv/bin/python -m pip install numpy matplotlib
.venv/bin/python docs/plot_flow.py flow.csv --out preview.png
```

Python is optional for the simulation. The viewer can also save a PNG using the P key.
