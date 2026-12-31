#include "app/UI.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include <algorithm>
#include <array>

namespace vortex2d {

namespace {

int scenarioIndex(Scenario scenario)
{
    switch (scenario) {
    case Scenario::LidDrivenCavity:
        return 0;
    case Scenario::CylinderFlow:
        return 1;
    case Scenario::AirfoilFlow:
        return 2;
    case Scenario::InteractiveSmoke:
        return 3;
    }
    return 1;
}

Scenario scenarioFromIndex(int index)
{
    switch (index) {
    case 0:
        return Scenario::LidDrivenCavity;
    case 1:
        return Scenario::CylinderFlow;
    case 2:
        return Scenario::AirfoilFlow;
    case 3:
        return Scenario::InteractiveSmoke;
    default:
        return Scenario::CylinderFlow;
    }
}

int visualizationIndex(ScalarVisualizationMode mode)
{
    switch (mode) {
    case ScalarVisualizationMode::Dye:
        return 0;
    case ScalarVisualizationMode::Vorticity:
        return 1;
    case ScalarVisualizationMode::Pressure:
        return 2;
    case ScalarVisualizationMode::VelocityMagnitude:
        return 3;
    case ScalarVisualizationMode::VelocityMagnitudeFixed:
        return 4;
    case ScalarVisualizationMode::Divergence:
        return 5;
    case ScalarVisualizationMode::VerticalVelocity:
        return 6;
    }
    return 1;
}

ScalarVisualizationMode visualizationFromIndex(int index)
{
    switch (index) {
    case 0:
        return ScalarVisualizationMode::Dye;
    case 1:
        return ScalarVisualizationMode::Vorticity;
    case 2:
        return ScalarVisualizationMode::Pressure;
    case 3:
        return ScalarVisualizationMode::VelocityMagnitude;
    case 4:
        return ScalarVisualizationMode::VelocityMagnitudeFixed;
    case 5:
        return ScalarVisualizationMode::Divergence;
    case 6:
        return ScalarVisualizationMode::VerticalVelocity;
    default:
        return ScalarVisualizationMode::Vorticity;
    }
}

int colormapIndex(Colormap colormap)
{
    switch (colormap) {
    case Colormap::Viridis:
        return 0;
    case Colormap::Plasma:
        return 1;
    case Colormap::CoolWarm:
        return 2;
    case Colormap::Grayscale:
        return 3;
    case Colormap::Inferno:
        return 4;
    }
    return 0;
}

Colormap colormapFromIndex(int index)
{
    switch (index) {
    case 0:
        return Colormap::Viridis;
    case 1:
        return Colormap::Plasma;
    case 2:
        return Colormap::CoolWarm;
    case 3:
        return Colormap::Grayscale;
    case 4:
        return Colormap::Inferno;
    default:
        return Colormap::Viridis;
    }
}

int poissonIndex(PoissonMethod method)
{
    switch (method) {
    case PoissonMethod::Jacobi:
        return 0;
    case PoissonMethod::GaussSeidel:
        return 1;
    case PoissonMethod::SOR:
        return 2;
    }
    return 2;
}

PoissonMethod poissonFromIndex(int index)
{
    switch (index) {
    case 0:
        return PoissonMethod::Jacobi;
    case 1:
        return PoissonMethod::GaussSeidel;
    case 2:
        return PoissonMethod::SOR;
    default:
        return PoissonMethod::SOR;
    }
}

} // namespace

UI::~UI()
{
    shutdown();
}

void UI::initialize(GLFWwindow* window, const char* glslVersion)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glslVersion);
    initialized_ = true;
}

void UI::shutdown() noexcept
{
    if (!initialized_) {
        return;
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    initialized_ = false;
}

void UI::beginFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UI::draw(SimulationApp& app, double fps)
{
    AppSettings& settings = app.settings();
    Solver& solver = app.solver();
    SolverParameters& params = solver.parameters();
    const AppDiagnostics& diagnostics = app.diagnostics();

    ImGui::SetNextWindowPos(ImVec2(14.0F, 14.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360.0F, 620.0F), ImGuiCond_FirstUseEver);
    ImGui::Begin("vortex2d");

    static constexpr double minDt = 1.0 / 1000.0;
    static constexpr double maxDt = 1.0 / 20.0;
    static constexpr double minViscosity = 1.0e-5;
    static constexpr double maxViscosity = 1.0e-1;
    static constexpr double minVelocity = 0.05;
    static constexpr double maxVelocity = 5.0;
    static constexpr double minVectorScale = 0.005;
    static constexpr double maxVectorScale = 0.25;
    static constexpr double minStreamlineStep = 0.002;
    static constexpr double maxStreamlineStep = 0.05;
    static constexpr double minRespawn = 0.0;
    static constexpr double maxRespawn = 8.0;

    if (ImGui::CollapsingHeader("Simulation", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Pause", &settings.paused);
        ImGui::SameLine();
        if (ImGui::Button("Step")) {
            app.stepOnce();
        }
        ImGui::SameLine();
        if (ImGui::Button("Reset")) {
            app.reset();
        }

        static constexpr std::array scenarioNames{
            "Lid-driven cavity", "Cylinder flow", "Airfoil flow", "Interactive smoke"};
        int scenario = scenarioIndex(solver.scenario());
        if (ImGui::Combo("Scenario", &scenario, scenarioNames.data(), static_cast<int>(scenarioNames.size()))) {
            app.configureScenario(scenarioFromIndex(scenario));
        }

        ImGui::Checkbox("VSync", &settings.vsync);
        ImGui::SliderScalar("dt", ImGuiDataType_Double, &settings.dt, &minDt, &maxDt, "%.5f");
    }

    if (ImGui::CollapsingHeader("Physics", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderScalar("Viscosity", ImGuiDataType_Double, &params.viscosity, &minViscosity, &maxViscosity, "%.5g", ImGuiSliderFlags_Logarithmic);
        ImGui::SliderScalar("Inlet velocity", ImGuiDataType_Double, &params.inletVelocity, &minVelocity, &maxVelocity, "%.3f");
        ImGui::SliderScalar("Lid velocity", ImGuiDataType_Double, &params.lidVelocity, &minVelocity, &maxVelocity, "%.3f");

        int pressureIterations = static_cast<int>(params.pressureIterations);
        if (ImGui::SliderInt("Pressure iterations", &pressureIterations, 20, 2000)) {
            params.pressureIterations = static_cast<std::size_t>(std::max(1, pressureIterations));
        }
        int diffusionIterations = static_cast<int>(params.diffusionIterations);
        if (ImGui::SliderInt("Diffusion iterations", &diffusionIterations, 1, 200)) {
            params.diffusionIterations = static_cast<std::size_t>(std::max(1, diffusionIterations));
        }

        static constexpr std::array poissonNames{"Jacobi", "Gauss-Seidel", "SOR"};
        int poisson = poissonIndex(params.pressureMethod);
        if (ImGui::Combo("Poisson", &poisson, poissonNames.data(), static_cast<int>(poissonNames.size()))) {
            params.pressureMethod = poissonFromIndex(poisson);
        }

        const double characteristicLength = 0.20 * std::min(solver.grid().width(), solver.grid().height());
        const double reynolds = params.viscosity > 0.0 ? params.inletVelocity * characteristicLength / params.viscosity : 0.0;
        ImGui::Text("Re ~= %.1f", reynolds);
    }

    if (ImGui::CollapsingHeader("Rendering", ImGuiTreeNodeFlags_DefaultOpen)) {
        static constexpr std::array visualizationNames{
            "Dye",
            "Vorticity",
            "Pressure",
            "Velocity magnitude",
            "Velocity magnitude fixed",
            "Divergence",
            "Vertical velocity v"};
        int visualization = visualizationIndex(settings.visualization);
        if (ImGui::Combo("Scalar", &visualization, visualizationNames.data(), static_cast<int>(visualizationNames.size()))) {
            settings.visualization = visualizationFromIndex(visualization);
        }

        static constexpr std::array colormapNames{"Viridis", "Plasma", "CoolWarm", "Grayscale", "Inferno"};
        int colormap = colormapIndex(settings.colormap);
        if (ImGui::Combo("Colormap", &colormap, colormapNames.data(), static_cast<int>(colormapNames.size()))) {
            settings.colormap = colormapFromIndex(colormap);
        }

        ImGui::Checkbox("Auto scale", &settings.autoScale);
        if (!settings.autoScale) {
            ImGui::InputDouble("Min", &settings.manualMin);
            ImGui::InputDouble("Max", &settings.manualMax);
        }
        ImGui::Checkbox("Show obstacle", &settings.showObstacle);
        ImGui::Checkbox("Show particles", &settings.showParticles);
        ImGui::Checkbox("Show vectors", &settings.showVectors);
        ImGui::Checkbox("Show streamlines", &settings.showStreamlines);

        int stride = static_cast<int>(settings.vectorStride);
        if (ImGui::SliderInt("Vector stride", &stride, 3, 32)) {
            settings.vectorStride = static_cast<std::size_t>(std::max(1, stride));
        }
        ImGui::SliderScalar("Vector scale", ImGuiDataType_Double, &settings.vectorScale, &minVectorScale, &maxVectorScale, "%.3f");

        int streamlineCount = static_cast<int>(settings.streamlineCount);
        if (ImGui::SliderInt("Streamlines", &streamlineCount, 4, 80)) {
            settings.streamlineCount = static_cast<std::size_t>(std::max(1, streamlineCount));
        }
        int streamlineSteps = static_cast<int>(settings.streamlineSteps);
        if (ImGui::SliderInt("Streamline steps", &streamlineSteps, 20, 400)) {
            settings.streamlineSteps = static_cast<std::size_t>(std::max(2, streamlineSteps));
        }
        ImGui::SliderScalar("Streamline step", ImGuiDataType_Double, &settings.streamlineStepSize, &minStreamlineStep, &maxStreamlineStep, "%.3f");

        ImGui::SliderFloat("Particle size", &settings.particleSize, 1.0F, 8.0F);
        ImGui::SliderScalar("Respawn rate", ImGuiDataType_Double, &settings.particleRespawnRate, &minRespawn, &maxRespawn, "%.2f");

        int particleCount = static_cast<int>(app.particles().settings().count);
        if (ImGui::SliderInt("Particles", &particleCount, 100, 30000)) {
            app.setParticleCount(static_cast<std::size_t>(particleCount));
        }

        if (ImGui::Button("Reset particles")) {
            app.resetParticles();
        }
        ImGui::SameLine();
        if (ImGui::Button("Screenshot")) {
            settings.screenshotRequested = true;
        }
    }

    if (ImGui::CollapsingHeader("Diagnostics", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Text("FPS: %.1f", fps);
        ImGui::Text("Step: %.3f ms", diagnostics.simulationStepMs);
        ImGui::Text("CFL: %.4f", diagnostics.cfl);
        ImGui::Text("Max |u|: %.4f", diagnostics.maxVelocity);
        ImGui::Text("Divergence L2: %.4e", diagnostics.divergenceNorm);
        ImGui::Text("Max divergence: %.4e", diagnostics.divergenceMax);
        ImGui::Text("Poisson residual: %.4e", diagnostics.poissonResidual);
        ImGui::Text("|u| inside obstacle: %.4e", diagnostics.obstacleVelocityNorm);
        ImGui::Text("Mean upstream |v|: %.4e", diagnostics.upstreamMeanAbsV);
        ImGui::Text("Grid: %zu x %zu", solver.grid().nx(), solver.grid().ny());
        ImGui::Text("Particles: %zu", app.particles().size());
    }

    ImGui::Separator();
    ImGui::Text("Keys: Space pause, N step, R reset, P screenshot, Esc quit");
    ImGui::End();
}

void UI::endFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool UI::wantsCaptureMouse() const noexcept
{
    return initialized_ && ImGui::GetIO().WantCaptureMouse;
}

} // namespace vortex2d
