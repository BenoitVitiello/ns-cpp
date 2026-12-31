#include "rendering/VectorFieldRenderer.hpp"

#include <glad/gl.h>

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace vortex2d {

namespace {

struct LineVertex {
    float x;
    float y;
    float r;
    float g;
    float b;
};

Vec2 toNdc(const Grid2D& grid, const DomainBounds& bounds, Vec2 p)
{
    const double tx = p.x / grid.width();
    const double ty = p.y / grid.height();
    return {
        bounds.minX + tx * (bounds.maxX - bounds.minX),
        bounds.minY + ty * (bounds.maxY - bounds.minY),
    };
}

void addLine(std::vector<LineVertex>& vertices, Vec2 a, Vec2 b, float r, float g, float blue)
{
    vertices.push_back({static_cast<float>(a.x), static_cast<float>(a.y), r, g, blue});
    vertices.push_back({static_cast<float>(b.x), static_cast<float>(b.y), r, g, blue});
}

} // namespace

VectorFieldRenderer::VectorFieldRenderer(VectorFieldRenderer&& other) noexcept
{
    *this = std::move(other);
}

VectorFieldRenderer& VectorFieldRenderer::operator=(VectorFieldRenderer&& other) noexcept
{
    if (this != &other) {
        destroy();
        vao_ = std::exchange(other.vao_, 0);
        vbo_ = std::exchange(other.vbo_, 0);
        shader_ = std::move(other.shader_);
        stride_ = std::exchange(other.stride_, 8);
        scale_ = std::exchange(other.scale_, 1.0);
    }
    return *this;
}

VectorFieldRenderer::~VectorFieldRenderer()
{
    destroy();
}

void VectorFieldRenderer::initialize(const std::filesystem::path& shaderDirectory)
{
    shader_.loadFromFiles(shaderDirectory / "vector_field.vert", shaderDirectory / "vector_field.frag");
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(LineVertex), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(LineVertex), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);
}

void VectorFieldRenderer::render(const VectorField2D& velocity,
                                 const ObstacleMask& obstacle,
                                 const DomainBounds& bounds,
                                 std::size_t stride,
                                 double scale)
{
    stride = std::max<std::size_t>(1, stride);
    const Grid2D& grid = velocity.grid();
    std::vector<LineVertex> vertices;
    vertices.reserve((grid.nx() / stride + 1) * (grid.ny() / stride + 1) * 6);

    const double domainScale = 0.5 * (bounds.maxX - bounds.minX) / std::max(grid.width(), 1.0e-12);
    const double arrowScale = scale * domainScale;

    for (std::size_t j = stride / 2; j < grid.ny(); j += stride) {
        for (std::size_t i = stride / 2; i < grid.nx(); i += stride) {
            if (obstacle.isSolid(i, j)) {
                continue;
            }

            const Vec2 centerDomain{grid.x(i), grid.y(j)};
            const Vec2 center = toNdc(grid, bounds, centerDomain);
            const Vec2 u{velocity.u()(i, j), velocity.v()(i, j)};
            const double length = std::hypot(u.x, u.y);
            if (length < 1.0e-9) {
                continue;
            }

            const Vec2 direction{u.x / length, u.y / length};
            const double visualLength = std::min(0.12, arrowScale * length);
            const Vec2 tip{center.x + visualLength * direction.x, center.y + visualLength * direction.y};
            addLine(vertices, center, tip, 0.90F, 0.93F, 0.96F);

            const Vec2 normal{-direction.y, direction.x};
            const double headLength = 0.28 * visualLength;
            const double headWidth = 0.14 * visualLength;
            const Vec2 h1{tip.x - headLength * direction.x + headWidth * normal.x,
                          tip.y - headLength * direction.y + headWidth * normal.y};
            const Vec2 h2{tip.x - headLength * direction.x - headWidth * normal.x,
                          tip.y - headLength * direction.y - headWidth * normal.y};
            addLine(vertices, tip, h1, 0.90F, 0.93F, 0.96F);
            addLine(vertices, tip, h2, 0.90F, 0.93F, 0.96F);
        }
    }

    if (vertices.empty()) {
        return;
    }

    shader_.use();
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<long>(vertices.size() * sizeof(LineVertex)),
                 vertices.data(),
                 GL_DYNAMIC_DRAW);
    glDrawArrays(GL_LINES, 0, static_cast<int>(vertices.size()));
    glBindVertexArray(0);
}

void VectorFieldRenderer::destroy() noexcept
{
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
}

} // namespace vortex2d
