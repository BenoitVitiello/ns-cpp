#include "core/Field.hpp"
#include "core/VectorField2D.hpp"
#include "numerics/Derivatives.hpp"
#include "numerics/PressureProjection.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>

using namespace vortex2d;

TEST_CASE("pressure projection reduces divergence", "[projection]")
{
    constexpr std::size_t n = 48;
    const double h = 1.0 / static_cast<double>(n - 1);
    const Grid2D grid(n, n, h, h);

    VectorField2D velocity(grid);
    Field<double> pressure(grid, 0.0);
    Field<double> divergenceField(grid, 0.0);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = static_cast<double>(i) * h;
            const double y = static_cast<double>(j) * h;
            velocity.u()(i, j) = std::numbers::pi * std::cos(std::numbers::pi * x) * std::sin(std::numbers::pi * y);
            velocity.v()(i, j) = std::numbers::pi * std::sin(std::numbers::pi * x) * std::cos(std::numbers::pi * y);
        }
    }

    ProjectionConfig config{};
    config.poisson.method = PoissonMethod::SOR;
    config.poisson.maxIterations = 5000;
    config.poisson.tolerance = 1.0e-8;
    config.poisson.omega = 1.85;

    const ProjectionStats stats = projectVelocity(velocity, pressure, divergenceField, 1.0, config);

    REQUIRE(stats.divergenceBefore > 1.0);
    REQUIRE(stats.divergenceAfter < 0.25 * stats.divergenceBefore);
}
