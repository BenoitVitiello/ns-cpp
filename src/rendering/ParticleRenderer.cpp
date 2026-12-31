#include "rendering/ParticleRenderer.hpp"

#include <glad/gl.h>

#include <utility>
#include <vector>

namespace vortex2d {

namespace {

struct PointVertex {
    float x;
    float y;
};

Vec2 toNdc(const Grid2D& grid, const DomainBounds& bounds, Vec2 p)
{
    return {
        bounds.minX + (p.x / grid.width()) * (bounds.maxX - bounds.minX),
        bounds.minY + (p.y / grid.height()) * (bounds.maxY - bounds.minY),
    };
}

} // namespace

ParticleRenderer::ParticleRenderer(ParticleRenderer&& other) noexcept
{
    *this = std::move(other);
}

ParticleRenderer& ParticleRenderer::operator=(ParticleRenderer&& other) noexcept
{
    if (this != &other) {
        destroy();
        vao_ = std::exchange(other.vao_, 0);
        vbo_ = std::exchange(other.vbo_, 0);
        shader_ = std::move(other.shader_);
    }
    return *this;
}

ParticleRenderer::~ParticleRenderer()
{
    destroy();
}

void ParticleRenderer::initialize(const std::filesystem::path& shaderDirectory)
{
    shader_.loadFromFiles(shaderDirectory / "particles.vert", shaderDirectory / "particles.frag");
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(PointVertex), nullptr);
    glBindVertexArray(0);
}

void ParticleRenderer::render(const ParticleSystem& particles, const Grid2D& grid, const DomainBounds& bounds, float pointSize)
{
    std::vector<PointVertex> vertices;
    vertices.reserve(particles.size());

    for (const Particle& particle : particles.particles()) {
        if (!particle.active) {
            continue;
        }
        const Vec2 p = toNdc(grid, bounds, particle.position);
        vertices.push_back({static_cast<float>(p.x), static_cast<float>(p.y)});
    }

    if (vertices.empty()) {
        return;
    }

    shader_.use();
    shader_.setFloat("u_point_size", pointSize);
    shader_.setVec3("u_color", 1.0F, 0.96F, 0.74F);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<long>(vertices.size() * sizeof(PointVertex)),
                 vertices.data(),
                 GL_DYNAMIC_DRAW);
    glDrawArrays(GL_POINTS, 0, static_cast<int>(vertices.size()));
    glBindVertexArray(0);
}

void ParticleRenderer::destroy() noexcept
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
