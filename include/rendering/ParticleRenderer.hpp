#pragma once

#include "core/ParticleSystem.hpp"
#include "rendering/ScalarFieldRenderer.hpp"
#include "rendering/Shader.hpp"

#include <filesystem>

namespace vortex2d {

class ParticleRenderer {
public:
    ParticleRenderer() = default;
    ParticleRenderer(const ParticleRenderer&) = delete;
    ParticleRenderer& operator=(const ParticleRenderer&) = delete;
    ParticleRenderer(ParticleRenderer&& other) noexcept;
    ParticleRenderer& operator=(ParticleRenderer&& other) noexcept;
    ~ParticleRenderer();

    void initialize(const std::filesystem::path& shaderDirectory);
    void render(const ParticleSystem& particles, const Grid2D& grid, const DomainBounds& bounds, float pointSize);

private:
    void destroy() noexcept;

    unsigned int vao_{0};
    unsigned int vbo_{0};
    Shader shader_{};
};

} // namespace vortex2d
