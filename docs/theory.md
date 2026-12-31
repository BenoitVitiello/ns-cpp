# Theory

## Incompressible Navier-Stokes

For a 2D velocity field `u = (u, v)`, pressure `p`, density-scaled viscosity `nu`, and body force `f`, the incompressible Navier-Stokes equations are:

```text
div(u) = 0
du/dt + (u . grad)u = -grad(p) + nu Laplacian(u) + f
```

The incompressibility constraint says that fluid volume is locally preserved. Numerically, this means the velocity field must be corrected so that its divergence is close to zero after every time step.

## Pressure as a Constraint

In incompressible flow, pressure is not advanced by its own evolution equation. It acts as a Lagrange multiplier that enforces `div(u) = 0`. Projection methods exploit this by first computing an intermediate velocity and then solving for a pressure field whose gradient removes the divergent part.

## Projection Method

Given an intermediate velocity `u*`, the projected velocity is:

```text
u^{n+1} = u* - dt grad(p)
```

Taking divergence and requiring `div(u^{n+1}) = 0` gives the pressure Poisson equation:

```text
Laplacian(p) = div(u*) / dt
```

After solving this linear system, subtracting `dt grad(p)` should reduce the divergence norm significantly.

## Vorticity

In 2D, vorticity is a scalar:

```text
omega = dv/dx - du/dy
```

It measures local rotation. Vorticity is often the most visually expressive diagnostic for wakes, shear layers, and vortex shedding.

## Reynolds Number

The Reynolds number estimates the ratio of inertial to viscous effects:

```text
Re = U L / nu
```

Large `Re` flows tend to form sharper wakes and thinner boundary layers. This solver is educational and uses simple diffusion and projection methods, so high-Re behavior should be treated as qualitative rather than validated turbulence prediction.
