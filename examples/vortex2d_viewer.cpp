#include "app/SimulationApp.hpp"
#include "app/UI.hpp"
#include "core/Field.hpp"
#include "numerics/Derivatives.hpp"
#include "rendering/ParticleRenderer.hpp"
#include "rendering/Renderer.hpp"
#include "rendering/ScalarFieldRenderer.hpp"
#include "rendering/StreamlineRenderer.hpp"
#include "rendering/VectorFieldRenderer.hpp"

#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace vortex2d;

namespace {

struct KeyLatch {
    bool previous{false};

    bool pressed(bool current)
    {
        const bool result = current && !previous;
        previous = current;
        return result;
    }
};

std::filesystem::path shaderDirectory(const char* argv0)
{
    std::vector<std::filesystem::path> candidates;

#ifdef VORTEX2D_SHADER_DIR
    candidates.emplace_back(VORTEX2D_SHADER_DIR);
#endif

    candidates.emplace_back("shaders");
    candidates.emplace_back("vortex2d/shaders");

    if (argv0 != nullptr) {
        const std::filesystem::path executable = std::filesystem::absolute(argv0).parent_path();
        candidates.push_back(executable / "shaders");
        candidates.push_back(executable / "../shaders");
        candidates.push_back(executable / "../../shaders");
    }

    for (const auto& candidate : candidates) {
        if (std::filesystem::exists(candidate / "scalar_field.vert")) {
            return std::filesystem::absolute(candidate);
        }
    }

    throw std::runtime_error("Could not locate shader directory. Set VORTEX2D_SHADER_DIR or run from the project root.");
}

Field<double> selectScalarField(const Solver& solver, ScalarVisualizationMode mode)
{
    switch (mode) {
    case ScalarVisualizationMode::Dye:
        return solver.dye();
    case ScalarVisualizationMode::Vorticity:
        return solver.vorticity();
    case ScalarVisualizationMode::Pressure:
        return solver.pressure();
    case ScalarVisualizationMode::VelocityMagnitude:
        return solver.velocity().magnitude();
    case ScalarVisualizationMode::VelocityMagnitudeFixed:
        return solver.velocity().magnitude();
    case ScalarVisualizationMode::Divergence:
        return solver.divergence();
    case ScalarVisualizationMode::VerticalVelocity:
        return solver.velocity().v();
    }
    return solver.vorticity();
}

bool cursorToDomain(GLFWwindow* window, const DomainBounds& bounds, const Grid2D& grid, double cursorX, double cursorY, Vec2& out)
{
    int width = 0;
    int height = 0;
    glfwGetWindowSize(window, &width, &height);
    if (width <= 0 || height <= 0) {
        return false;
    }

    const double ndcX = 2.0 * cursorX / static_cast<double>(width) - 1.0;
    const double ndcY = 1.0 - 2.0 * cursorY / static_cast<double>(height);
    if (ndcX < bounds.minX || ndcX > bounds.maxX || ndcY < bounds.minY || ndcY > bounds.maxY) {
        return false;
    }

    const double tx = (ndcX - bounds.minX) / (bounds.maxX - bounds.minX);
    const double ty = (ndcY - bounds.minY) / (bounds.maxY - bounds.minY);
    out = {tx * grid.width(), ty * grid.height()};
    return true;
}

void injectSmoke(GLFWwindow* window,
                 SimulationApp& app,
                 const DomainBounds& bounds,
                 double cursorX,
                 double cursorY,
                 double previousX,
                 double previousY)
{
    Solver& solver = app.solver();
    const Grid2D& grid = solver.grid();
    Vec2 p{};
    if (!cursorToDomain(window, bounds, grid, cursorX, cursorY, p)) {
        return;
    }

    const auto [ci, cj] = grid.cellAtClamped(p.x, p.y);
    const int radius = 4;
    const double impulseX = 0.08 * (cursorX - previousX);
    const double impulseY = -0.08 * (cursorY - previousY);

    for (int dj = -radius; dj <= radius; ++dj) {
        for (int di = -radius; di <= radius; ++di) {
            const int ii = static_cast<int>(ci) + di;
            const int jj = static_cast<int>(cj) + dj;
            if (!grid.inBounds(ii, jj)) {
                continue;
            }
            const auto i = static_cast<std::size_t>(ii);
            const auto j = static_cast<std::size_t>(jj);
            if (solver.obstacle().isSolid(i, j)) {
                continue;
            }

            const double r2 = static_cast<double>(di * di + dj * dj);
            const double weight = std::max(0.0, 1.0 - r2 / static_cast<double>(radius * radius + 1));
            solver.dye()(i, j) = std::max(solver.dye()(i, j), weight);
            solver.velocity().u()(i, j) += weight * impulseX;
            solver.velocity().v()(i, j) += weight * impulseY;
        }
    }
}

std::filesystem::path writeScreenshot(int width, int height, std::size_t frameIndex)
{
    std::filesystem::create_directories("outputs/screenshots");

    std::vector<unsigned char> pixels(static_cast<std::size_t>(width * height * 3));
    std::vector<unsigned char> flipped(pixels.size());
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    const std::size_t rowBytes = static_cast<std::size_t>(width * 3);
    for (int y = 0; y < height; ++y) {
        const std::size_t src = static_cast<std::size_t>(height - 1 - y) * rowBytes;
        const std::size_t dst = static_cast<std::size_t>(y) * rowBytes;
        std::copy_n(pixels.data() + src, rowBytes, flipped.data() + dst);
    }

    const auto now = std::chrono::system_clock::now().time_since_epoch();
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
    const std::filesystem::path output =
        std::filesystem::path("outputs/screenshots") /
        ("vortex2d_" + std::to_string(millis) + "_frame_" + std::to_string(frameIndex) + ".png");

    if (stbi_write_png(output.string().c_str(), width, height, 3, flipped.data(), width * 3) == 0) {
        throw std::runtime_error("Failed to write screenshot: " + output.string());
    }
    return output;
}

void glfwErrorCallback(int code, const char* description)
{
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}

} // namespace

int main(int argc, char** argv)
{
    try {
        glfwSetErrorCallback(glfwErrorCallback);
        if (glfwInit() == GLFW_FALSE) {
            throw std::runtime_error("Failed to initialize GLFW");
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

        GLFWwindow* window = glfwCreateWindow(1280, 720, "vortex2d - cylinder wake", nullptr, nullptr);
        if (window == nullptr) {
            glfwTerminate();
            throw std::runtime_error("Failed to create GLFW window");
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        if (gladLoadGL(glfwGetProcAddress) == 0) {
            glfwDestroyWindow(window);
            glfwTerminate();
            throw std::runtime_error("Failed to load OpenGL functions with GLAD");
        }

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_PROGRAM_POINT_SIZE);

        const std::filesystem::path shaders = shaderDirectory(argc > 0 ? argv[0] : nullptr);

        const Grid2D grid(192, 108, 2.0 / 192.0, 1.0 / 108.0);
        SimulationApp app(grid);
        app.solver().parameters().pressureIterations = 600;
        app.solver().parameters().diffusionIterations = 30;
        app.solver().parameters().viscosity = 2.5e-3;
        app.settings().dt = 1.0 / 300.0;

        {
            Renderer renderer;
            ScalarFieldRenderer scalarRenderer;
            VectorFieldRenderer vectorRenderer;
            ParticleRenderer particleRenderer;
            StreamlineRenderer streamlineRenderer;
            UI ui;

            scalarRenderer.initialize(shaders);
            vectorRenderer.initialize(shaders);
            particleRenderer.initialize(shaders);
            streamlineRenderer.initialize(shaders);
            ui.initialize(window);

            KeyLatch spaceLatch;
            KeyLatch stepLatch;
            KeyLatch resetLatch;
            KeyLatch screenshotLatch;
            bool lastVsync = app.settings().vsync;
            double previousCursorX = 0.0;
            double previousCursorY = 0.0;
            glfwGetCursorPos(window, &previousCursorX, &previousCursorY);

            auto fpsStart = std::chrono::steady_clock::now();
            int fpsFrames = 0;
            double fps = 0.0;

            while (glfwWindowShouldClose(window) == GLFW_FALSE) {
            glfwPollEvents();

            if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            if (spaceLatch.pressed(glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)) {
                app.settings().paused = !app.settings().paused;
            }
            if (stepLatch.pressed(glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS)) {
                app.stepOnce();
            }
            if (resetLatch.pressed(glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)) {
                app.reset();
            }
            if (screenshotLatch.pressed(glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS)) {
                app.settings().screenshotRequested = true;
            }

            if (lastVsync != app.settings().vsync) {
                glfwSwapInterval(app.settings().vsync ? 1 : 0);
                lastVsync = app.settings().vsync;
            }

            int framebufferWidth = 0;
            int framebufferHeight = 0;
            glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
            const DomainBounds bounds = renderer.domainBounds(app.solver().grid(), framebufferWidth, framebufferHeight);

            double cursorX = 0.0;
            double cursorY = 0.0;
            glfwGetCursorPos(window, &cursorX, &cursorY);
            if (app.solver().scenario() == Scenario::InteractiveSmoke &&
                glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS &&
                !ui.wantsCaptureMouse()) {
                injectSmoke(window, app, bounds, cursorX, cursorY, previousCursorX, previousCursorY);
            }
            previousCursorX = cursorX;
            previousCursorY = cursorY;

            app.update();

            renderer.clear(framebufferWidth, framebufferHeight);

            Field<double> scalar = selectScalarField(app.solver(), app.settings().visualization);
            ScalarRenderSettings scalarSettings{};
            scalarSettings.mode = app.settings().visualization;
            scalarSettings.colormap = app.settings().colormap;
            scalarSettings.autoScale = app.settings().autoScale;
            scalarSettings.manualMin = app.settings().manualMin;
            scalarSettings.manualMax = app.settings().manualMax;
            scalarSettings.showObstacle = app.settings().showObstacle;
            if (app.settings().visualization == ScalarVisualizationMode::VelocityMagnitudeFixed) {
                scalarSettings.autoScale = false;
                scalarSettings.manualMin = 0.0;
                scalarSettings.manualMax = std::max(0.1, 1.5 * app.solver().parameters().inletVelocity);
            }
            scalarRenderer.render(scalar, app.solver().obstacle(), bounds, scalarSettings);

            if (app.settings().showStreamlines) {
                streamlineRenderer.render(app.solver().velocity(),
                                          app.solver().obstacle(),
                                          bounds,
                                          app.settings().streamlineCount,
                                          app.settings().streamlineSteps,
                                          app.settings().streamlineStepSize);
            }
            if (app.settings().showVectors) {
                vectorRenderer.render(app.solver().velocity(),
                                      app.solver().obstacle(),
                                      bounds,
                                      app.settings().vectorStride,
                                      app.settings().vectorScale);
            }
            if (app.settings().showParticles) {
                particleRenderer.render(app.particles(), app.solver().grid(), bounds, app.settings().particleSize);
            }

            ++fpsFrames;
            const auto now = std::chrono::steady_clock::now();
            const double elapsed = std::chrono::duration<double>(now - fpsStart).count();
            if (elapsed >= 0.5) {
                fps = static_cast<double>(fpsFrames) / elapsed;
                fpsFrames = 0;
                fpsStart = now;
            }

            ui.beginFrame();
            ui.draw(app, fps);
            ui.endFrame();

            if (app.settings().screenshotRequested) {
                app.settings().screenshotRequested = false;
                const std::filesystem::path screenshot =
                    writeScreenshot(framebufferWidth, framebufferHeight, app.diagnostics().frameIndex);
                std::cout << "Wrote screenshot: " << screenshot << '\n';
            }

            glfwSwapBuffers(window);
            }

            ui.shutdown();
        }
        glfwDestroyWindow(window);
        glfwTerminate();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "vortex2d_viewer error: " << error.what() << '\n';
        glfwTerminate();
        return 1;
    }
}
