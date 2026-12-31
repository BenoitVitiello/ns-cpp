# Numerical Method

## Grid and Fields

The current implementation uses a cell-centered uniform Cartesian grid. Scalar fields are stored in row-major contiguous arrays, and velocity is represented by two scalar fields `u` and `v` on the same grid.

## Finite Differences

Interior derivatives use centered differences:

```text
df/dx ~= (f[i+1,j] - f[i-1,j]) / (2 dx)
df/dy ~= (f[i,j+1] - f[i,j-1]) / (2 dy)
```

Boundary derivatives fall back to one-sided differences where needed. The scalar Laplacian uses the standard five-point stencil.

## Semi-Lagrangian Advection

For scalar field `q`, the semi-Lagrangian update traces backward from the current cell center:

```text
q_new(x) = q_old(x - dt u(x))
```

The backtraced position is clamped to the domain and sampled with bilinear interpolation. This is stable for large time steps but introduces numerical diffusion.

## Diffusion

Diffusion is discretized implicitly:

```text
(I - dt nu Laplacian) q_new = q_old
```

The first implementation solves this system with Jacobi iterations. This is simple and robust, though slower than multigrid or conjugate-gradient methods.

## Pressure Projection

Projection computes the divergence of the intermediate velocity, solves:

```text
Laplacian(p) = div(u*) / dt
```

and applies:

```text
u = u* - dt grad(p)
```

The project includes Jacobi, Gauss-Seidel, and SOR Poisson iterations with residual tracking.

## Boundary Conditions

Implemented boundary helpers:

- no-slip walls;
- moving top wall for lid-driven cavity;
- left Dirichlet inflow and right zero-gradient outflow;
- free-slip top and bottom boundaries for external-flow demos;
- no-slip obstacle cells.

The cylinder and airfoil demos initialize the fluid region to uniform inflow,
then enforce free-slip top/bottom boundaries and no-slip obstacle cells before
and after projection. See `boundary_conditions.md` for the current external-flow
configuration and its limitations.

The implementation uses simple cell-centered boundary assignment. More advanced CFD treatment should distinguish normal and tangential velocity components at faces, especially near curved obstacles.
