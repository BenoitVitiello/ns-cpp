#include "numerics/PressureProjection.hpp"

#include "numerics/Derivatives.hpp"

#include <stdexcept>

namespace vortex2d {

ProjectionStats projectVelocity(VectorField2D& velocity,
                                Field<double>& pressure,
                                Field<double>& divergenceField,
                                double dt,
                                const ProjectionConfig& config)
{
    if (dt <= 0.0) {
        throw std::invalid_argument("Projection time step must be positive");
    }

    const auto& grid = velocity.grid();
    if (pressure.grid().nx() != grid.nx() || pressure.grid().ny() != grid.ny()) {
        pressure.resize(grid, 0.0);
    }
    if (divergenceField.grid().nx() != grid.nx() || divergenceField.grid().ny() != grid.ny()) {
        divergenceField.resize(grid, 0.0);
    }
    if (config.obstacle != nullptr &&
        (config.obstacle->grid().nx() != grid.nx() || config.obstacle->grid().ny() != grid.ny())) {
        throw std::invalid_argument("Projection obstacle mask must match velocity grid");
    }

    computeDivergence(velocity, divergenceField);
    if (config.obstacle != nullptr) {
        for (std::size_t j = 0; j < grid.ny(); ++j) {
            for (std::size_t i = 0; i < grid.nx(); ++i) {
                if (config.obstacle->isSolid(i, j)) {
                    divergenceField(i, j) = 0.0;
                }
            }
        }
    }

    ProjectionStats stats{};
    stats.divergenceBefore = l2NormInterior(divergenceField);

    Field<double> rhs(grid, 0.0);
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            rhs(i, j) = divergenceField(i, j) / dt;
        }
    }

    PoissonSolver solver(config.poisson);
    stats.poisson = solver.solve(rhs, pressure);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            if (config.obstacle != nullptr && config.obstacle->isSolid(i, j)) {
                velocity.u()(i, j) = 0.0;
                velocity.v()(i, j) = 0.0;
                continue;
            }
            const Vec2 gradP = gradient(pressure, i, j);
            velocity.u()(i, j) -= dt * gradP.x;
            velocity.v()(i, j) -= dt * gradP.y;
        }
    }

    computeDivergence(velocity, divergenceField);
    if (config.obstacle != nullptr) {
        for (std::size_t j = 0; j < grid.ny(); ++j) {
            for (std::size_t i = 0; i < grid.nx(); ++i) {
                if (config.obstacle->isSolid(i, j)) {
                    divergenceField(i, j) = 0.0;
                }
            }
        }
    }
    stats.divergenceAfter = l2NormInterior(divergenceField);
    return stats;
}

} // namespace vortex2d
