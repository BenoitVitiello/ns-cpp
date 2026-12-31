#include "core/Solver.hpp"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>

using namespace vortex2d;

namespace {

bool fieldIsFinite(const Solver& solver)
{
    for (double value : solver.velocity().u().data()) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    for (double value : solver.velocity().v().data()) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    for (double value : solver.pressure().data()) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    for (double value : solver.divergence().data()) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
}

} // namespace

TEST_CASE("external-flow scenarios initialize with uniform inflow upstream", "[external-flow]")
{
    const Grid2D grid(128, 72, 2.0 / 128.0, 1.0 / 72.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::CylinderFlow);

    REQUIRE(solver.parameters().boundary.type == BoundaryType::InflowOutflow);
    REQUIRE_FALSE(solver.parameters().boundary.noSlipTopBottom);
    REQUIRE(solver.upstreamMeanAbsVerticalVelocity() < 1.0e-14);
    REQUIRE(solver.upstreamMeanInletVelocityError() < 1.0e-14);
    REQUIRE(solver.obstacleVelocityNorm() == 0.0);
}

TEST_CASE("external-flow projection reduces divergence and preserves solid no-slip", "[external-flow][projection]")
{
    const Grid2D grid(128, 72, 2.0 / 128.0, 1.0 / 72.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::CylinderFlow);
    solver.step(1.0 / 300.0);

    const ProjectionStats& stats = solver.lastProjectionStats();
    REQUIRE(stats.divergenceBefore > 0.0);
    REQUIRE(stats.divergenceAfter < stats.divergenceBefore);
    REQUIRE(solver.obstacleVelocityNorm() == 0.0);
    REQUIRE(solver.upstreamMeanAbsVerticalVelocity() < 5.0e-3);
}

TEST_CASE("cylinder external flow remains bounded for 1000 conservative steps", "[external-flow][stability]")
{
    const Grid2D grid(80, 45, 2.0 / 80.0, 1.0 / 45.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::CylinderFlow);
    solver.parameters().inletVelocity = 0.45;
    solver.parameters().viscosity = 2.5e-3;
    solver.parameters().pressureIterations = 600;
    solver.parameters().diffusionIterations = 30;

    constexpr double dt = 1.0 / 300.0;
    double maxVelocitySeen = 0.0;
    double maxUpstreamAbsV = 0.0;
    double maxObstacleVelocity = 0.0;
    double maxCfl = 0.0;
    bool allFinite = true;

    for (int step = 0; step < 1000; ++step) {
        solver.step(dt);
        allFinite = allFinite && fieldIsFinite(solver);
        maxVelocitySeen = std::max(maxVelocitySeen, solver.velocity().maxMagnitude());
        maxUpstreamAbsV = std::max(maxUpstreamAbsV, solver.upstreamMeanAbsVerticalVelocity());
        maxObstacleVelocity = std::max(maxObstacleVelocity, solver.obstacleVelocityNorm());
        maxCfl = std::max(maxCfl, solver.courantNumber(dt));
    }

    REQUIRE(allFinite);
    REQUIRE(maxVelocitySeen < 2.0);
    REQUIRE(maxUpstreamAbsV < 0.05);
    REQUIRE(maxObstacleVelocity == 0.0);
    REQUIRE(maxCfl < 1.0);
}

TEST_CASE("airfoil external flow remains bounded for 1000 conservative steps", "[external-flow][stability]")
{
    const Grid2D grid(96, 48, 2.0 / 96.0, 1.0 / 48.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::AirfoilFlow);
    solver.parameters().inletVelocity = 0.45;
    solver.parameters().viscosity = 2.5e-3;
    solver.parameters().pressureIterations = 600;
    solver.parameters().diffusionIterations = 30;

    constexpr double dt = 1.0 / 300.0;
    double maxVelocitySeen = 0.0;
    double maxUpstreamAbsV = 0.0;
    double maxObstacleVelocity = 0.0;
    double maxCfl = 0.0;
    bool allFinite = true;

    for (int step = 0; step < 1000; ++step) {
        solver.step(dt);
        allFinite = allFinite && fieldIsFinite(solver);
        maxVelocitySeen = std::max(maxVelocitySeen, solver.velocity().maxMagnitude());
        maxUpstreamAbsV = std::max(maxUpstreamAbsV, solver.upstreamMeanAbsVerticalVelocity());
        maxObstacleVelocity = std::max(maxObstacleVelocity, solver.obstacleVelocityNorm());
        maxCfl = std::max(maxCfl, solver.courantNumber(dt));
    }

    REQUIRE(allFinite);
    REQUIRE(maxVelocitySeen < 2.0);
    REQUIRE(maxUpstreamAbsV < 0.05);
    REQUIRE(maxObstacleVelocity == 0.0);
    REQUIRE(maxCfl < 1.0);
}
