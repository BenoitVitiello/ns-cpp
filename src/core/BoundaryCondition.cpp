#include "core/BoundaryCondition.hpp"

#include <algorithm>
#include <stdexcept>

namespace vortex2d {

namespace {

void applyLeftInflowRightOutflow(VectorField2D& velocity, double inletVelocity)
{
    const auto& grid = velocity.grid();
    if (grid.empty()) {
        return;
    }

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        velocity.u()(0, j) = inletVelocity;
        velocity.v()(0, j) = 0.0;

        if (grid.nx() > 1) {
            velocity.u()(grid.nx() - 1, j) = velocity.u()(grid.nx() - 2, j);
            velocity.v()(grid.nx() - 1, j) = velocity.v()(grid.nx() - 2, j);
        }
    }
}

} // namespace

void applyNoSlipWalls(VectorField2D& velocity)
{
    const auto& grid = velocity.grid();
    if (grid.empty()) {
        return;
    }

    for (std::size_t i = 0; i < grid.nx(); ++i) {
        velocity.u()(i, 0) = 0.0;
        velocity.v()(i, 0) = 0.0;
        velocity.u()(i, grid.ny() - 1) = 0.0;
        velocity.v()(i, grid.ny() - 1) = 0.0;
    }

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        velocity.u()(0, j) = 0.0;
        velocity.v()(0, j) = 0.0;
        velocity.u()(grid.nx() - 1, j) = 0.0;
        velocity.v()(grid.nx() - 1, j) = 0.0;
    }
}

void applyLidDrivenCavity(VectorField2D& velocity, double lidVelocity)
{
    applyNoSlipWalls(velocity);

    const auto& grid = velocity.grid();
    if (grid.empty()) {
        return;
    }

    const std::size_t top = grid.ny() - 1;
    for (std::size_t i = 0; i < grid.nx(); ++i) {
        velocity.u()(i, top) = lidVelocity;
        velocity.v()(i, top) = 0.0;
    }
}

void applyInflowOutflow(VectorField2D& velocity, double inletVelocity, bool noSlipTopBottom)
{
    const auto& grid = velocity.grid();
    if (grid.empty()) {
        return;
    }

    applyLeftInflowRightOutflow(velocity, inletVelocity);

    if (grid.ny() > 1) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            if (noSlipTopBottom) {
                velocity.u()(i, 0) = 0.0;
                velocity.v()(i, 0) = 0.0;
                velocity.u()(i, grid.ny() - 1) = 0.0;
                velocity.v()(i, grid.ny() - 1) = 0.0;
            } else {
                velocity.v()(i, 0) = 0.0;
                velocity.v()(i, grid.ny() - 1) = 0.0;
                if (grid.ny() > 2) {
                    velocity.u()(i, 0) = velocity.u()(i, 1);
                    velocity.u()(i, grid.ny() - 1) = velocity.u()(i, grid.ny() - 2);
                }
            }
        }
    }

    applyLeftInflowRightOutflow(velocity, inletVelocity);
}

void initializeUniformInflow(VectorField2D& velocity, const ObstacleMask& obstacle, double inletVelocity)
{
    const auto& grid = velocity.grid();
    if (obstacle.grid().nx() != grid.nx() || obstacle.grid().ny() != grid.ny()) {
        throw std::invalid_argument("Obstacle mask grid must match velocity grid");
    }

    velocity.fill(inletVelocity, 0.0);
    applyObstacleNoSlip(velocity, obstacle);
}

void applyObstacleNoSlip(VectorField2D& velocity, const ObstacleMask& obstacle)
{
    const auto& grid = velocity.grid();
    if (obstacle.grid().nx() != grid.nx() || obstacle.grid().ny() != grid.ny()) {
        throw std::invalid_argument("Obstacle mask grid must match velocity grid");
    }

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            if (obstacle.isSolid(i, j)) {
                velocity.u()(i, j) = 0.0;
                velocity.v()(i, j) = 0.0;
            }
        }
    }
}

void applyBoundaryConditions(VectorField2D& velocity, const ObstacleMask& obstacle, const BoundarySettings& settings)
{
    switch (settings.type) {
    case BoundaryType::NoSlipWalls:
        applyNoSlipWalls(velocity);
        break;
    case BoundaryType::LidDrivenCavity:
        applyLidDrivenCavity(velocity, settings.lidVelocity);
        break;
    case BoundaryType::InflowOutflow:
        applyInflowOutflow(velocity, settings.inletVelocity, settings.noSlipTopBottom);
        break;
    }

    applyObstacleNoSlip(velocity, obstacle);
}

} // namespace vortex2d
