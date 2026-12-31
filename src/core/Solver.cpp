#include "core/Solver.hpp"

#include "numerics/Advection.hpp"
#include "numerics/Derivatives.hpp"
#include "numerics/Diffusion.hpp"
#include "numerics/PressureProjection.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace vortex2d {

Solver::Solver(const Grid2D& grid)
    : grid_(grid),
      velocity_(grid),
      pressure_(grid, 0.0),
      divergence_(grid, 0.0),
      dye_(grid, 0.0),
      vorticity_(grid, 0.0),
      obstacle_(grid),
      velocityTemp_(grid),
      scalarTemp_(grid, 0.0)
{
    reset();
}

void Solver::reset()
{
    velocity_.fill(0.0, 0.0);
    pressure_.fill(0.0);
    divergence_.fill(0.0);
    dye_.fill(0.0);
    vorticity_.fill(0.0);
    obstacle_.clear();
    applyScenarioSetup();
}

void Solver::configureScenario(Scenario scenario)
{
    scenario_ = scenario;
    reset();
}

void Solver::step(double dt)
{
    if (dt <= 0.0) {
        return;
    }

    syncBoundarySettings();

    applyBoundaryConditions(velocity_, obstacle_, parameters_.boundary);

    advectVelocity(velocity_, velocity_, dt, velocityTemp_);
    applyBoundaryConditions(velocityTemp_, obstacle_, parameters_.boundary);

    diffuseVelocity(velocityTemp_, parameters_.viscosity, dt, parameters_.diffusionIterations, velocity_);
    applyBoundaryConditions(velocity_, obstacle_, parameters_.boundary);

    ProjectionConfig projectionConfig{};
    projectionConfig.poisson.method = parameters_.pressureMethod;
    projectionConfig.poisson.boundaryMode =
        isExternalFlowScenario() ? PoissonBoundaryMode::ExternalFlow : PoissonBoundaryMode::DirichletZero;
    projectionConfig.poisson.maxIterations = parameters_.pressureIterations;
    projectionConfig.poisson.tolerance = 1.0e-7;
    projectionConfig.poisson.omega = 1.7;
    projectionConfig.obstacle = &obstacle_;
    lastProjectionStats_ = projectVelocity(velocity_, pressure_, divergence_, dt, projectionConfig);

    applyBoundaryConditions(velocity_, obstacle_, parameters_.boundary);
    applyObstacleNoSlip(velocity_, obstacle_);

    advectScalar(dye_, velocity_, dt, scalarTemp_);
    dye_.swap(scalarTemp_);
    applyObstacleNoSlip(velocity_, obstacle_);
    computeDivergence(velocity_, divergence_);
    computeVorticity(velocity_, vorticity_);
}

void Solver::applyScenarioSetup()
{
    const double width = grid_.width();
    const double height = grid_.height();

    switch (scenario_) {
    case Scenario::LidDrivenCavity:
        parameters_.boundary.type = BoundaryType::LidDrivenCavity;
        parameters_.boundary.lidVelocity = parameters_.lidVelocity;
        parameters_.boundary.noSlipTopBottom = true;
        applyLidDrivenCavity(velocity_, parameters_.lidVelocity);
        break;

    case Scenario::CylinderFlow:
        parameters_.boundary.type = BoundaryType::InflowOutflow;
        parameters_.boundary.inletVelocity = parameters_.inletVelocity;
        parameters_.boundary.noSlipTopBottom = false;
        obstacle_.addCircle(0.30 * width, 0.5 * height, 0.085 * std::min(width, height));
        initializeExternalFlow();
        break;

    case Scenario::AirfoilFlow:
        parameters_.boundary.type = BoundaryType::InflowOutflow;
        parameters_.boundary.inletVelocity = parameters_.inletVelocity;
        parameters_.boundary.noSlipTopBottom = false;
        obstacle_.addNacaAirfoil(0.32 * width, 0.5 * height, 0.24 * width, 0.12, 5.0 * std::numbers::pi / 180.0);
        initializeExternalFlow();
        break;

    case Scenario::InteractiveSmoke:
        parameters_.boundary.type = BoundaryType::NoSlipWalls;
        parameters_.boundary.noSlipTopBottom = true;
        applyNoSlipWalls(velocity_);
        for (std::size_t j = grid_.ny() / 3; j < 2 * grid_.ny() / 3; ++j) {
            const std::size_t i = grid_.nx() / 4;
            dye_(i, j) = 1.0;
            velocity_.u()(i, j) = 1.0;
        }
        break;
    }

    applyObstacleNoSlip(velocity_, obstacle_);
    computeVorticity(velocity_, vorticity_);
    computeDivergence(velocity_, divergence_);
}

void Solver::syncBoundarySettings()
{
    parameters_.boundary.lidVelocity = parameters_.lidVelocity;
    parameters_.boundary.inletVelocity = parameters_.inletVelocity;
    if (isExternalFlowScenario()) {
        parameters_.boundary.type = BoundaryType::InflowOutflow;
        parameters_.boundary.noSlipTopBottom = false;
    }
}

void Solver::initializeExternalFlow()
{
    initializeUniformInflow(velocity_, obstacle_, parameters_.inletVelocity);
    applyBoundaryConditions(velocity_, obstacle_, parameters_.boundary);
}

bool Solver::isExternalFlowScenario() const noexcept
{
    return scenario_ == Scenario::CylinderFlow || scenario_ == Scenario::AirfoilFlow;
}

double Solver::obstacleMinX() const
{
    double minX = std::numeric_limits<double>::infinity();
    for (std::size_t j = 0; j < grid_.ny(); ++j) {
        for (std::size_t i = 0; i < grid_.nx(); ++i) {
            if (obstacle_.isSolid(i, j)) {
                minX = std::min(minX, grid_.x(i));
            }
        }
    }
    return minX;
}

double Solver::courantNumber(double dt) const
{
    const double h = std::min(grid_.dx(), grid_.dy());
    return h > 0.0 ? velocity_.maxMagnitude() * dt / h : 0.0;
}

double Solver::maxDivergence() const
{
    double maxValue = 0.0;
    for (double value : divergence_.data()) {
        maxValue = std::max(maxValue, std::abs(value));
    }
    return maxValue;
}

double Solver::obstacleVelocityNorm() const
{
    double maxValue = 0.0;
    for (std::size_t j = 0; j < grid_.ny(); ++j) {
        for (std::size_t i = 0; i < grid_.nx(); ++i) {
            if (obstacle_.isSolid(i, j)) {
                maxValue = std::max(maxValue, std::hypot(velocity_.u()(i, j), velocity_.v()(i, j)));
            }
        }
    }
    return maxValue;
}

double Solver::upstreamMeanAbsVerticalVelocity() const
{
    const double minSolidX = obstacleMinX();
    if (!std::isfinite(minSolidX)) {
        return 0.0;
    }

    const double upstreamLimit = std::max(0.0, minSolidX - 2.0 * grid_.dx());
    double sum = 0.0;
    std::size_t count = 0;
    for (std::size_t j = 1; j + 1 < grid_.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid_.nx(); ++i) {
            if (grid_.x(i) >= upstreamLimit || obstacle_.isSolid(i, j)) {
                continue;
            }
            sum += std::abs(velocity_.v()(i, j));
            ++count;
        }
    }
    return count > 0 ? sum / static_cast<double>(count) : 0.0;
}

double Solver::upstreamMeanInletVelocityError() const
{
    const double minSolidX = obstacleMinX();
    if (!std::isfinite(minSolidX)) {
        return 0.0;
    }

    const double upstreamLimit = std::max(0.0, minSolidX - 2.0 * grid_.dx());
    double sum = 0.0;
    std::size_t count = 0;
    for (std::size_t j = 1; j + 1 < grid_.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid_.nx(); ++i) {
            if (grid_.x(i) >= upstreamLimit || obstacle_.isSolid(i, j)) {
                continue;
            }
            const double du = velocity_.u()(i, j) - parameters_.inletVelocity;
            const double dv = velocity_.v()(i, j);
            sum += std::hypot(du, dv);
            ++count;
        }
    }
    return count > 0 ? sum / static_cast<double>(count) : 0.0;
}

void Solver::resizeTemporaries()
{
    velocityTemp_.resize(grid_);
    scalarTemp_.resize(grid_, 0.0);
}

} // namespace vortex2d
