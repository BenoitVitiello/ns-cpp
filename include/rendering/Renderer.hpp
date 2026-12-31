#pragma once

#include "core/Grid2D.hpp"
#include "rendering/ScalarFieldRenderer.hpp"

namespace vortex2d {

class Renderer {
public:
    Renderer() = default;
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) noexcept = default;
    Renderer& operator=(Renderer&&) noexcept = default;
    virtual ~Renderer() = default;

    void setClearColor(float r, float g, float b, float a = 1.0F) noexcept;
    void clear(int framebufferWidth, int framebufferHeight) const;
    [[nodiscard]] DomainBounds domainBounds(const Grid2D& grid, int framebufferWidth, int framebufferHeight) const noexcept;

private:
    float clearR_{0.03F};
    float clearG_{0.035F};
    float clearB_{0.040F};
    float clearA_{1.0F};
};

} // namespace vortex2d
