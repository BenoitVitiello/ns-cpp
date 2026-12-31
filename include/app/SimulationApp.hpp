#pragma once

#include "core/ParticleSystem.hpp"
#include "core/Solver.hpp"
#include "rendering/ScalarFieldRenderer.hpp"

#include <cstddef>

namespace vortex2d {

struct AppSettings {
    bool paused{false};
    bool vsync{true};
    bool showVectors{true};
    bool showParticles{true};
    bool showStreamlines{false};
    bool showObstacle{true};
    bool autoScale{true};
    bool screenshotRequested{false};
    double dt{1.0 / 300.0};
    double manualMin{-1.0};
    double manualMax{1.0};
    std::size_t vectorStride{8};
    double vectorScale{0.04};
    std::size_t streamlineCount{28};
    std::size_t streamlineSteps{180};
    double streamlineStepSize{0.012};
    float particleSize{2.0F};
    double particleRespawnRate{1.0};
    ScalarVisualizationMode visualization{ScalarVisualizationMode::Vorticity};
    Colormap colormap{Colormap::CoolWarm};
};

struct AppDiagnostics {
    double simulationStepMs{0.0};
    double cfl{0.0};
    double maxVelocity{0.0};
    double divergenceNorm{0.0};
    double divergenceMax{0.0};
    double poissonResidual{0.0};
    double obstacleVelocityNorm{0.0};
    double upstreamMeanAbsV{0.0};
    std::size_t frameIndex{0};
};

class SimulationApp {
public:
    explicit SimulationApp(const Grid2D& grid);

    [[nodiscard]] Solver& solver() noexcept { return solver_; }
    [[nodiscard]] const Solver& solver() const noexcept { return solver_; }
    [[nodiscard]] ParticleSystem& particles() noexcept { return particles_; }
    [[nodiscard]] const ParticleSystem& particles() const noexcept { return particles_; }
    [[nodiscard]] AppSettings& settings() noexcept { return settings_; }
    [[nodiscard]] const AppSettings& settings() const noexcept { return settings_; }
    [[nodiscard]] AppDiagnostics& diagnostics() noexcept { return diagnostics_; }
    [[nodiscard]] const AppDiagnostics& diagnostics() const noexcept { return diagnostics_; }

    void update();
    void stepOnce();
    void reset();
    void configureScenario(Scenario scenario);
    void setParticleCount(std::size_t count);
    void resetParticles();

private:
    void advanceSimulation();

    Solver solver_;
    ParticleSystem particles_{6000};
    AppSettings settings_{};
    AppDiagnostics diagnostics_{};
};

} // namespace vortex2d
