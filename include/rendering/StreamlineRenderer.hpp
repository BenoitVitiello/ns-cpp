#pragma once

#include "core/Obstacle.hpp"
#include "core/VectorField2D.hpp"
#include "rendering/ScalarFieldRenderer.hpp"
#include "rendering/Shader.hpp"

#include <cstddef>
#include <filesystem>

namespace vortex2d {

class StreamlineRenderer {
public:
    StreamlineRenderer() = default;
    StreamlineRenderer(const StreamlineRenderer&) = delete;
    StreamlineRenderer& operator=(const StreamlineRenderer&) = delete;
    StreamlineRenderer(StreamlineRenderer&& other) noexcept;
    StreamlineRenderer& operator=(StreamlineRenderer&& other) noexcept;
    ~StreamlineRenderer();

    void initialize(const std::filesystem::path& shaderDirectory);
    void render(const VectorField2D& velocity,
                const ObstacleMask& obstacle,
                const DomainBounds& bounds,
                std::size_t seedCount,
                std::size_t maxSteps,
                double stepSize);

private:
    void destroy() noexcept;

    unsigned int vao_{0};
    unsigned int vbo_{0};
    Shader shader_{};
};

} // namespace vortex2d
