#include "numerics/Advection.hpp"

#include <algorithm>

namespace vortex2d {

void advectScalar(const Field<double>& source, const VectorField2D& velocity, double dt, Field<double>& destination)
{
    const auto& grid = source.grid();
    if (destination.grid().nx() != grid.nx() || destination.grid().ny() != grid.ny()) {
        destination.resize(grid, 0.0);
    }

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = grid.x(i);
            const double y = grid.y(j);
            const Vec2 u = velocity.sampleClamped(x, y);
            const double backX = std::clamp(x - dt * u.x, 0.5 * grid.dx(), grid.width() - 0.5 * grid.dx());
            const double backY = std::clamp(y - dt * u.y, 0.5 * grid.dy(), grid.height() - 0.5 * grid.dy());
            destination(i, j) = source.sampleClamped(backX, backY);
        }
    }
}

void advectVelocity(const VectorField2D& source, const VectorField2D& velocity, double dt, VectorField2D& destination)
{
    const auto& grid = source.grid();
    if (destination.grid().nx() != grid.nx() || destination.grid().ny() != grid.ny()) {
        destination.resize(grid);
    }

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = grid.x(i);
            const double y = grid.y(j);
            const Vec2 u = velocity.sampleClamped(x, y);
            const double backX = std::clamp(x - dt * u.x, 0.5 * grid.dx(), grid.width() - 0.5 * grid.dx());
            const double backY = std::clamp(y - dt * u.y, 0.5 * grid.dy(), grid.height() - 0.5 * grid.dy());
            const Vec2 sampled = source.sampleClamped(backX, backY);
            destination.u()(i, j) = sampled.x;
            destination.v()(i, j) = sampled.y;
        }
    }
}

} // namespace vortex2d
