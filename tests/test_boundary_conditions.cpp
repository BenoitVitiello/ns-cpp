#include "core/BoundaryCondition.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace vortex2d;

TEST_CASE("no-slip boundary condition zeros wall velocities", "[boundary]")
{
    const Grid2D grid(16, 12, 1.0, 1.0);
    VectorField2D velocity(grid);
    velocity.fill(1.0, -2.0);

    applyNoSlipWalls(velocity);

    for (std::size_t i = 0; i < grid.nx(); ++i) {
        REQUIRE(velocity.u()(i, 0) == 0.0);
        REQUIRE(velocity.v()(i, 0) == 0.0);
        REQUIRE(velocity.u()(i, grid.ny() - 1) == 0.0);
        REQUIRE(velocity.v()(i, grid.ny() - 1) == 0.0);
    }
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        REQUIRE(velocity.u()(0, j) == 0.0);
        REQUIRE(velocity.v()(0, j) == 0.0);
        REQUIRE(velocity.u()(grid.nx() - 1, j) == 0.0);
        REQUIRE(velocity.v()(grid.nx() - 1, j) == 0.0);
    }

    REQUIRE(velocity.u()(8, 6) == 1.0);
    REQUIRE(velocity.v()(8, 6) == -2.0);
}

TEST_CASE("lid-driven cavity applies moving top wall", "[boundary]")
{
    const Grid2D grid(20, 20, 1.0, 1.0);
    VectorField2D velocity(grid);
    velocity.fill(0.0, 0.0);

    applyLidDrivenCavity(velocity, 1.5);

    for (std::size_t i = 0; i < grid.nx(); ++i) {
        REQUIRE(velocity.u()(i, grid.ny() - 1) == 1.5);
        REQUIRE(velocity.v()(i, grid.ny() - 1) == 0.0);
        REQUIRE(velocity.u()(i, 0) == 0.0);
        REQUIRE(velocity.v()(i, 0) == 0.0);
    }
}

TEST_CASE("inflow-outflow boundary uses free-slip top and bottom by default for external flow", "[boundary]")
{
    const Grid2D grid(12, 8, 1.0, 1.0);
    VectorField2D velocity(grid);
    velocity.fill(0.25, 0.10);

    for (std::size_t i = 0; i < grid.nx(); ++i) {
        velocity.u()(i, 1) = 1.0 + static_cast<double>(i);
        velocity.u()(i, grid.ny() - 2) = 2.0 + static_cast<double>(i);
    }

    applyInflowOutflow(velocity, 0.5, false);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        REQUIRE(velocity.u()(0, j) == 0.5);
        REQUIRE(velocity.v()(0, j) == 0.0);
        REQUIRE(velocity.u()(grid.nx() - 1, j) == velocity.u()(grid.nx() - 2, j));
        REQUIRE(velocity.v()(grid.nx() - 1, j) == velocity.v()(grid.nx() - 2, j));
    }

    for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
        REQUIRE(velocity.v()(i, 0) == 0.0);
        REQUIRE(velocity.v()(i, grid.ny() - 1) == 0.0);
        REQUIRE(velocity.u()(i, 0) == velocity.u()(i, 1));
        REQUIRE(velocity.u()(i, grid.ny() - 1) == velocity.u()(i, grid.ny() - 2));
    }
}

TEST_CASE("obstacle no-slip condition zeros solid cells", "[boundary][obstacle]")
{
    const Grid2D grid(40, 24, 1.0 / 40.0, 1.0 / 24.0);
    VectorField2D velocity(grid);
    velocity.fill(2.0, -1.0);

    ObstacleMask obstacle(grid);
    obstacle.addCircle(0.5, 0.5, 0.15);
    REQUIRE(obstacle.solidCount() > 0);

    applyObstacleNoSlip(velocity, obstacle);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            if (obstacle.isSolid(i, j)) {
                REQUIRE(velocity.u()(i, j) == 0.0);
                REQUIRE(velocity.v()(i, j) == 0.0);
            }
        }
    }
}
