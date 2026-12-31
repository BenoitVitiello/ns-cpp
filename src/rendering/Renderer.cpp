#include "rendering/Renderer.hpp"

#include <glad/gl.h>

#include <algorithm>

namespace vortex2d {

void Renderer::setClearColor(float r, float g, float b, float a) noexcept
{
    clearR_ = r;
    clearG_ = g;
    clearB_ = b;
    clearA_ = a;
}

void Renderer::clear(int framebufferWidth, int framebufferHeight) const
{
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(clearR_, clearG_, clearB_, clearA_);
    glClear(GL_COLOR_BUFFER_BIT);
}

DomainBounds Renderer::domainBounds(const Grid2D& grid, int framebufferWidth, int framebufferHeight) const noexcept
{
    const float windowAspect = framebufferHeight > 0
                                   ? static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight)
                                   : 1.0F;
    const float domainAspect = static_cast<float>(grid.width() / grid.height());

    DomainBounds bounds{};
    if (domainAspect > windowAspect) {
        const float height = std::clamp(windowAspect / domainAspect, 0.0F, 1.0F);
        bounds.minX = -1.0F;
        bounds.maxX = 1.0F;
        bounds.minY = -height;
        bounds.maxY = height;
    } else {
        const float width = std::clamp(domainAspect / windowAspect, 0.0F, 1.0F);
        bounds.minX = -width;
        bounds.maxX = width;
        bounds.minY = -1.0F;
        bounds.maxY = 1.0F;
    }
    return bounds;
}

} // namespace vortex2d
