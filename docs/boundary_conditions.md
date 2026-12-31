# Boundary Conditions

`vortex2d` is an educational, cell-centered incompressible-flow solver. The
boundary conditions below are intended to make the default cylinder and airfoil
demos visually plausible and numerically stable. They are not a substitute for a
validated external-flow CFD discretization.

## External Flow

The cylinder and airfoil scenarios use an external-flow configuration:

- left boundary: Dirichlet inflow, `u = inletVelocity`, `v = 0`;
- right boundary: zero-gradient outflow, copied from the adjacent interior
  column;
- top and bottom boundaries: free-slip by default, `v = 0` and zero normal
  gradient for `u`;
- obstacle cells: no-slip, `u = 0`, `v = 0`.

The velocity field is initialized to uniform inflow throughout the fluid region
and is zeroed inside solid cells. This avoids the large startup transient caused
by pushing a uniform inlet into a domain initially at rest.

The pressure solve uses a simple external-flow pressure boundary mode for these
scenarios: zero normal pressure gradient at the inlet and free-slip boundaries,
with a zero pressure reference at the outlet.

## Step Order

For cylinder and airfoil flow, a time step follows this order:

1. apply velocity boundary conditions to the current field;
2. advect velocity;
3. reapply domain and obstacle boundary conditions;
4. diffuse velocity;
5. reapply domain and obstacle boundary conditions;
6. solve pressure and project velocity;
7. reapply domain and obstacle boundary conditions;
8. explicitly zero velocity in solid cells;
9. advect scalar dye and update diagnostics.

Passive particles are advected by the viewer after the solver step.

## Diagnostics

The viewer reports:

- CFL number;
- L2 divergence;
- maximum divergence;
- maximum velocity magnitude;
- pressure Poisson residual;
- maximum velocity norm inside obstacle cells;
- mean upstream `|v|` before the obstacle.

For a stable external-flow run, the upstream `|v|` should remain small, velocity
inside the obstacle should remain zero, and the projection should reduce
divergence each step.

## Limitations

The implementation uses a collocated Cartesian grid with velocities and pressure
stored at cell centers. The obstacle treatment is a binary cell mask, not a
body-fitted or cut-cell boundary. Pressure projection is solved with stationary
iterations and simple boundary assignments. These choices are useful for a small
educational viewer, but they can introduce pressure-boundary artifacts, local
mass-conservation errors near obstacles, and grid-aligned stair-stepping around
curved geometry.

Do not use the current solver for production aerodynamic prediction, lift/drag
estimation, or validated Reynolds-number studies without substantial numerical
upgrades and benchmark validation.
