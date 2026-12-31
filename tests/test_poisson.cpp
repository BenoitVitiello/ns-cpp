#include "core/Field.hpp"
#include "numerics/PoissonSolver.hpp"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <numbers>
#include <stdexcept>

using namespace vortex2d;

TEST_CASE("SOR Poisson solver converges on a manufactured solution", "[poisson]")
{
    constexpr std::size_t n = 48;
    const double h = 1.0 / static_cast<double>(n - 1);
    const Grid2D grid(n, n, h, h);

    Field<double> rhs(grid, 0.0);
    Field<double> solution(grid, 0.0);
    Field<double> exact(grid, 0.0);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = static_cast<double>(i) * h;
            const double y = static_cast<double>(j) * h;
            exact(i, j) = std::sin(std::numbers::pi * x) * std::sin(std::numbers::pi * y);
            rhs(i, j) = -2.0 * std::numbers::pi * std::numbers::pi * exact(i, j);
        }
    }

    PoissonSolver solver({PoissonMethod::SOR, 5000, 1.0e-8, 1.85});
    const PoissonStats stats = solver.solve(rhs, solution);

    double error = 0.0;
    std::size_t count = 0;
    for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
            const double diff = solution(i, j) - exact(i, j);
            error += diff * diff;
            ++count;
        }
    }
    error = std::sqrt(error / static_cast<double>(count));

    REQUIRE(stats.finalResidual < stats.initialResidual);
    REQUIRE(stats.finalResidual < 1.0e-5);
    REQUIRE(error < 1.0e-3);
}

TEST_CASE("an exact initial guess converges without a sweep", "[poisson]")
{
    const Grid2D grid(9, 7, 0.25, 0.125);
    Field<double> rhs(grid, 0.0), solution(grid, 0.0);
    const auto stats = PoissonSolver{}.solve(rhs, solution);
    REQUIRE(stats.converged);
    REQUIRE(stats.iterations == 0);
    REQUIRE(stats.residualHistory.size() == 1);
    REQUIRE(stats.finalResidual == 0.0);
}

TEST_CASE("a reused solution adopts the new spacing even at the same resolution", "[poisson]")
{
    const Grid2D first(9, 7, 0.25, 0.125);
    const Grid2D second(9, 7, 0.5, 0.0625);
    Field<double> solution(first, 1.0), rhs(second, 0.0);
    const PoissonSolver solver;
    REQUIRE_THROWS_AS(solver.residualL2(rhs, solution), std::invalid_argument);
    const auto stats = solver.solve(rhs, solution);
    REQUIRE(stats.converged);
    REQUIRE(solution.grid().dx() == second.dx());
    REQUIRE(solution.grid().dy() == second.dy());
    REQUIRE(solver.residualL2(rhs, solution) == 0.0);
}
