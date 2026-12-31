#include "rendering/StreamlineRenderer.hpp"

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
    return {
        bounds.minX + (p.x / grid.width()) * (bounds.maxX - bounds.minX),
        bounds.minY + (p.y / grid.height()) * (bounds.maxY - bounds.minY),
    };
}

bool inFluid(const Grid2D& grid, const ObstacleMask& obstacle, Vec2 p)
{
    if (p.x < 0.0 || p.x > grid.width() || p.y < 0.0 || p.y > grid.height()) {
        return false;
    }
    const auto [i, j] = grid.cellAtClamped(p.x, p.y);
    return !obstacle.isSolid(i, j);
}

void addLine(std::vector<LineVertex>& vertices, Vec2 a, Vec2 b)
{
    vertices.push_back({static_cast<float>(a.x), static_cast<float>(a.y), 0.78F, 0.90F, 1.0F});
    vertices.push_back({static_cast<float>(b.x), static_cast<float>(b.y), 0.78F, 0.90F, 1.0F});
}

} // namespace

StreamlineRenderer::StreamlineRenderer(StreamlineRenderer&& other) noexcept
{
    *this = std::move(other);
}

StreamlineRenderer& StreamlineRenderer::operator=(StreamlineRenderer&& other) noexcept
{
    if (this != &other) {
        destroy();
        vao_ = std::exchange(other.vao_, 0);
        vbo_ = std::exchange(other.vbo_, 0);
        shader_ = std::move(other.shader_);
    }
    return *this;
}

StreamlineRenderer::~StreamlineRenderer()
{
    destroy();
}

void StreamlineRenderer::initialize(const std::filesystem::path& shaderDirectory)
{
    shader_.loadFromFiles(shaderDirectory / "streamlines.vert", shaderDirectory / "streamlines.frag");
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

void StreamlineRenderer::render(const VectorField2D& velocity,
                                const ObstacleMask& obstacle,
                                const DomainBounds& bounds,
                                std::size_t seedCount,
                                std::size_t maxSteps,
                                double stepSize)
{
    const Grid2D& grid = velocity.grid();
    seedCount = std::max<std::size_t>(2, seedCount);
    maxSteps = std::max<std::size_t>(2, maxSteps);
    stepSize = std::max(stepSize, 1.0e-5);

    std::vector<LineVertex> vertices;
    vertices.reserve(seedCount * maxSteps * 2);

    for (std::size_t seed = 0; seed < seedCount; ++seed) {
        const double y = (static_cast<double>(seed) + 0.5) / static_cast<double>(seedCount) * grid.height();
        Vec2 p{1.5 * grid.dx(), y};
        if (!inFluid(grid, obstacle, p)) {
            continue;
        }

        for (std::size_t step = 0; step < maxSteps; ++step) {
            const Vec2 u0 = velocity.sampleClamped(p.x, p.y);
            const double speed = std::hypot(u0.x, u0.y);
            if (speed < 1.0e-8) {
                break;
            }

            const Vec2 midpoint{p.x + 0.5 * stepSize * u0.x, p.y + 0.5 * stepSize * u0.y};
            const Vec2 u1 = velocity.sampleClamped(midpoint.x, midpoint.y);
            const Vec2 next{p.x + stepSize * u1.x, p.y + stepSize * u1.y};
            if (!inFluid(grid, obstacle, next)) {
                break;
            }

            addLine(vertices, toNdc(grid, bounds, p), toNdc(grid, bounds, next));
            p = next;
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

void StreamlineRenderer::destroy() noexcept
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
