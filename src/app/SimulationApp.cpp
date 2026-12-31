#include "app/SimulationApp.hpp"

#include "numerics/Derivatives.hpp"

#include <chrono>

namespace vortex2d {

SimulationApp::SimulationApp(const Grid2D& grid) : solver_(grid)
{
    configureScenario(Scenario::CylinderFlow);
}

void SimulationApp::update()
{
    if (!settings_.paused) {
        advanceSimulation();
    }
}

void SimulationApp::stepOnce()
{
    advanceSimulation();
}

void SimulationApp::reset()
{
    solver_.reset();
    resetParticles();
}

void SimulationApp::configureScenario(Scenario scenario)
{
    solver_.configureScenario(scenario);

    switch (scenario) {
    case Scenario::LidDrivenCavity:
        settings_.visualization = ScalarVisualizationMode::Vorticity;
        settings_.colormap = Colormap::CoolWarm;
        settings_.showParticles = false;
        break;
    case Scenario::CylinderFlow:
        settings_.visualization = ScalarVisualizationMode::Vorticity;
        settings_.colormap = Colormap::CoolWarm;
        settings_.showParticles = true;
        break;
    case Scenario::AirfoilFlow:
        settings_.visualization = ScalarVisualizationMode::VelocityMagnitude;
        settings_.colormap = Colormap::Viridis;
        settings_.showParticles = true;
        break;
    case Scenario::InteractiveSmoke:
        settings_.visualization = ScalarVisualizationMode::Dye;
        settings_.colormap = Colormap::Viridis;
        settings_.showParticles = false;
        break;
    }

    resetParticles();
}

void SimulationApp::setParticleCount(std::size_t count)
{
    particles_.settings().count = count;
    resetParticles();
}

void SimulationApp::resetParticles()
{
    if (solver_.scenario() == Scenario::LidDrivenCavity || solver_.scenario() == Scenario::InteractiveSmoke) {
        particles_.resetUniform(solver_.grid(), &solver_.obstacle());
    } else {
        particles_.resetInlet(solver_.grid(), &solver_.obstacle());
    }
}

void SimulationApp::advanceSimulation()
{
    const auto begin = std::chrono::steady_clock::now();
    solver_.step(settings_.dt);
    if (settings_.showParticles) {
        particles_.advect(solver_.velocity(), solver_.obstacle(), settings_.dt, settings_.particleRespawnRate);
    }
    const auto end = std::chrono::steady_clock::now();

    diagnostics_.simulationStepMs = std::chrono::duration<double, std::milli>(end - begin).count();
    diagnostics_.cfl = solver_.courantNumber(settings_.dt);
    diagnostics_.maxVelocity = solver_.velocity().maxMagnitude();
    diagnostics_.divergenceNorm = l2NormInterior(solver_.divergence());
    diagnostics_.divergenceMax = solver_.maxDivergence();
    diagnostics_.poissonResidual = solver_.lastProjectionStats().poisson.finalResidual;
    diagnostics_.obstacleVelocityNorm = solver_.obstacleVelocityNorm();
    diagnostics_.upstreamMeanAbsV = solver_.upstreamMeanAbsVerticalVelocity();
    ++diagnostics_.frameIndex;
}

} // namespace vortex2d
