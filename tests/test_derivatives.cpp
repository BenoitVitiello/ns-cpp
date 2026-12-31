#include "core/Field.hpp"
#include "core/VectorField2D.hpp"
#include "numerics/Derivatives.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace vortex2d;

TEST_CASE("central differences recover analytic scalar derivatives", "[derivatives]")
{
    const Grid2D grid(64, 48, 1.0 / 64.0, 1.0 / 48.0);
    Field<double> f(grid, 0.0);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = grid.x(i);
            const double y = grid.y(j);
            f(i, j) = x * x + 3.0 * y + 0.25;
        }
    }

    for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
            REQUIRE(derivativeX(f, i, j) == Catch::Approx(2.0 * grid.x(i)).margin(1.0e-12));
            REQUIRE(derivativeY(f, i, j) == Catch::Approx(3.0).margin(1.0e-12));
            REQUIRE(laplacian(f, i, j) == Catch::Approx(2.0).margin(1.0e-10));
        }
    }
}

TEST_CASE("divergence and vorticity match simple analytic fields", "[derivatives]")
{
    const Grid2D grid(50, 50, 1.0 / 50.0, 1.0 / 50.0);
    VectorField2D velocity(grid);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = grid.x(i);
            const double y = grid.y(j);
            velocity.u()(i, j) = x * x - y;
            velocity.v()(i, j) = x - y * y;
        }
    }

    for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
            const double expectedDivergence = 2.0 * grid.x(i) - 2.0 * grid.y(j);
            REQUIRE(divergence(velocity, i, j) == Catch::Approx(expectedDivergence).margin(1.0e-12));
            REQUIRE(vorticity(velocity, i, j) == Catch::Approx(2.0).margin(1.0e-12));
        }
    }
}
