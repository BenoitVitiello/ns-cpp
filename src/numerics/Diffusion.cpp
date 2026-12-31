#include "numerics/Diffusion.hpp"

#include <algorithm>

namespace vortex2d {

namespace {

void copyBoundary(const Field<double>& source, Field<double>& destination)
{
    const auto& grid = source.grid();
    if (grid.empty()) {
        return;
    }
    for (std::size_t i = 0; i < grid.nx(); ++i) {
        destination(i, 0) = source(i, 0);
        destination(i, grid.ny() - 1) = source(i, grid.ny() - 1);
    }
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        destination(0, j) = source(0, j);
        destination(grid.nx() - 1, j) = source(grid.nx() - 1, j);
    }
}

} // namespace

void diffuseScalar(const Field<double>& source,
                   double diffusivity,
                   double dt,
                   std::size_t iterations,
                   Field<double>& destination)
{
    const auto& grid = source.grid();
    if (destination.grid().nx() != grid.nx() || destination.grid().ny() != grid.ny()) {
        destination.resize(grid, 0.0);
    }

    destination = source;
    if (iterations == 0 || diffusivity <= 0.0 || dt <= 0.0 || grid.nx() <= 2 || grid.ny() <= 2) {
        return;
    }

    Field<double> next(grid, 0.0);
    const double ax = diffusivity * dt / (grid.dx() * grid.dx());
    const double ay = diffusivity * dt / (grid.dy() * grid.dy());
    const double denom = 1.0 + 2.0 * ax + 2.0 * ay;

    for (std::size_t iter = 0; iter < iterations; ++iter) {
        copyBoundary(source, next);
        for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
            for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
                next(i, j) =
                    (source(i, j) + ax * (destination(i + 1, j) + destination(i - 1, j)) +
                     ay * (destination(i, j + 1) + destination(i, j - 1))) /
                    denom;
            }
        }
        destination.swap(next);
    }
}

void diffuseVelocity(const VectorField2D& source,
                     double viscosity,
                     double dt,
                     std::size_t iterations,
                     VectorField2D& destination)
{
    const auto& grid = source.grid();
    if (destination.grid().nx() != grid.nx() || destination.grid().ny() != grid.ny()) {
        destination.resize(grid);
    }

    diffuseScalar(source.u(), viscosity, dt, iterations, destination.u());
    diffuseScalar(source.v(), viscosity, dt, iterations, destination.v());
}

} // namespace vortex2d
