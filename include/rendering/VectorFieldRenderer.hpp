#pragma once

#include "core/Obstacle.hpp"
#include "core/VectorField2D.hpp"
#include "rendering/ScalarFieldRenderer.hpp"
#include "rendering/Shader.hpp"

#include <filesystem>
#include <cstddef>

namespace vortex2d {

class VectorFieldRenderer {
public:
    VectorFieldRenderer() = default;
    VectorFieldRenderer(const VectorFieldRenderer&) = delete;
    VectorFieldRenderer& operator=(const VectorFieldRenderer&) = delete;
    VectorFieldRenderer(VectorFieldRenderer&& other) noexcept;
    VectorFieldRenderer& operator=(VectorFieldRenderer&& other) noexcept;
    ~VectorFieldRenderer();

    void initialize(const std::filesystem::path& shaderDirectory);
    void render(const VectorField2D& velocity,
                const ObstacleMask& obstacle,
                const DomainBounds& bounds,
                std::size_t stride,
                double scale);

    void setStride(std::size_t stride) noexcept { stride_ = stride == 0 ? 1 : stride; }
    void setScale(double scale) noexcept { scale_ = scale; }
    [[nodiscard]] std::size_t stride() const noexcept { return stride_; }
    [[nodiscard]] double scale() const noexcept { return scale_; }

private:
    void destroy() noexcept;

    unsigned int vao_{0};
    unsigned int vbo_{0};
    Shader shader_{};
    std::size_t stride_{8};
    double scale_{1.0};
};

} // namespace vortex2d
