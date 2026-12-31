#pragma once

#include "core/BoundaryCondition.hpp"
#include "core/Field.hpp"
#include "core/Obstacle.hpp"
#include "core/VectorField2D.hpp"
#include "numerics/PoissonSolver.hpp"
#include "numerics/PressureProjection.hpp"

#include <cstddef>

namespace vortex2d {

enum class Scenario {
    LidDrivenCavity,
    CylinderFlow,
    AirfoilFlow,
    InteractiveSmoke
};

struct SolverParameters {
    double viscosity{2.5e-3};
    double density{1.0};
    double inletVelocity{0.45};
    double lidVelocity{1.0};
    std::size_t pressureIterations{600};
    std::size_t diffusionIterations{30};
    double reynoldsNumber{40.0};
    BoundarySettings boundary{};
    PoissonMethod pressureMethod{PoissonMethod::SOR};
};

class Solver {
public:
    explicit Solver(const Grid2D& grid);

    void reset();
    void configureScenario(Scenario scenario);
    void step(double dt);

    [[nodiscard]] const Grid2D& grid() const noexcept { return grid_; }
    [[nodiscard]] VectorField2D& velocity() noexcept { return velocity_; }
    [[nodiscard]] const VectorField2D& velocity() const noexcept { return velocity_; }
    [[nodiscard]] Field<double>& pressure() noexcept { return pressure_; }
    [[nodiscard]] const Field<double>& pressure() const noexcept { return pressure_; }
    [[nodiscard]] Field<double>& divergence() noexcept { return divergence_; }
    [[nodiscard]] const Field<double>& divergence() const noexcept { return divergence_; }
    [[nodiscard]] Field<double>& dye() noexcept { return dye_; }
    [[nodiscard]] const Field<double>& dye() const noexcept { return dye_; }
    [[nodiscard]] Field<double>& vorticity() noexcept { return vorticity_; }
    [[nodiscard]] const Field<double>& vorticity() const noexcept { return vorticity_; }
    [[nodiscard]] ObstacleMask& obstacle() noexcept { return obstacle_; }
    [[nodiscard]] const ObstacleMask& obstacle() const noexcept { return obstacle_; }
    [[nodiscard]] SolverParameters& parameters() noexcept { return parameters_; }
    [[nodiscard]] const SolverParameters& parameters() const noexcept { return parameters_; }
    [[nodiscard]] Scenario scenario() const noexcept { return scenario_; }
    [[nodiscard]] const ProjectionStats& lastProjectionStats() const noexcept { return lastProjectionStats_; }
    [[nodiscard]] double courantNumber(double dt) const;
    [[nodiscard]] double maxDivergence() const;
    [[nodiscard]] double obstacleVelocityNorm() const;
    [[nodiscard]] double upstreamMeanAbsVerticalVelocity() const;
    [[nodiscard]] double upstreamMeanInletVelocityError() const;

private:
    void applyScenarioSetup();
    void syncBoundarySettings();
    void initializeExternalFlow();
    [[nodiscard]] bool isExternalFlowScenario() const noexcept;
    [[nodiscard]] double obstacleMinX() const;
    void resizeTemporaries();

    Grid2D grid_{};
    VectorField2D velocity_{};
    Field<double> pressure_{};
    Field<double> divergence_{};
    Field<double> dye_{};
    Field<double> vorticity_{};
    ObstacleMask obstacle_{};
    SolverParameters parameters_{};
    Scenario scenario_{Scenario::LidDrivenCavity};
    ProjectionStats lastProjectionStats_{};

    VectorField2D velocityTemp_{};
    Field<double> scalarTemp_{};
};

} // namespace vortex2d
