#pragma once

#include "app/SimulationApp.hpp"

struct GLFWwindow;

namespace vortex2d {

class UI {
public:
    UI() = default;
    UI(const UI&) = delete;
    UI& operator=(const UI&) = delete;
    ~UI();

    void initialize(GLFWwindow* window, const char* glslVersion = "#version 330");
    void shutdown() noexcept;
    void beginFrame();
    void draw(SimulationApp& app, double fps);
    void endFrame();
    [[nodiscard]] bool wantsCaptureMouse() const noexcept;

private:
    bool initialized_{false};
};

} // namespace vortex2d
