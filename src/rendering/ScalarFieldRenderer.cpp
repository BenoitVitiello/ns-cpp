#include "rendering/ScalarFieldRenderer.hpp"

#include <glad/gl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vortex2d {

namespace {

std::pair<double, double> finiteMinMax(const Field<double>& field)
{
    double minValue = 0.0;
    double maxValue = 1.0;
    bool initialized = false;

    for (double value : field.data()) {
        if (!std::isfinite(value)) {
            continue;
        }
        if (!initialized) {
            minValue = value;
            maxValue = value;
            initialized = true;
        } else {
            minValue = std::min(minValue, value);
            maxValue = std::max(maxValue, value);
        }
    }

    if (!initialized || minValue == maxValue) {
        return {minValue, minValue + 1.0};
    }
    return {minValue, maxValue};
}

int colormapIndex(Colormap colormap)
{
    switch (colormap) {
    case Colormap::Viridis:
        return 0;
    case Colormap::Plasma:
        return 1;
    case Colormap::CoolWarm:
        return 2;
    case Colormap::Grayscale:
        return 3;
    case Colormap::Inferno:
        return 4;
    }
    return 0;
}

} // namespace

ScalarFieldRenderer::ScalarFieldRenderer(ScalarFieldRenderer&& other) noexcept
{
    *this = std::move(other);
}

ScalarFieldRenderer& ScalarFieldRenderer::operator=(ScalarFieldRenderer&& other) noexcept
{
    if (this != &other) {
        destroy();
        vao_ = std::exchange(other.vao_, 0);
        vbo_ = std::exchange(other.vbo_, 0);
        scalarTexture_ = std::exchange(other.scalarTexture_, 0);
        obstacleTexture_ = std::exchange(other.obstacleTexture_, 0);
        shader_ = std::move(other.shader_);
        textureWidth_ = std::exchange(other.textureWidth_, 0);
        textureHeight_ = std::exchange(other.textureHeight_, 0);
        lastMin_ = std::exchange(other.lastMin_, 0.0);
        lastMax_ = std::exchange(other.lastMax_, 1.0);
        colormap_ = other.colormap_;
    }
    return *this;
}

ScalarFieldRenderer::~ScalarFieldRenderer()
{
    destroy();
}

void ScalarFieldRenderer::initialize(const std::filesystem::path& shaderDirectory)
{
    shader_.loadFromFiles(shaderDirectory / "scalar_field.vert", shaderDirectory / "scalar_field.frag");

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 24, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);

    glGenTextures(1, &scalarTexture_);
    glBindTexture(GL_TEXTURE_2D, scalarTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenTextures(1, &obstacleTexture_);
    glBindTexture(GL_TEXTURE_2D, obstacleTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void ScalarFieldRenderer::render(const Field<double>& field,
                                 const ObstacleMask& obstacle,
                                 const DomainBounds& bounds,
                                 const ScalarRenderSettings& settings)
{
    if (!shader_.valid()) {
        throw std::logic_error("ScalarFieldRenderer used before initialize()");
    }

    colormap_ = settings.colormap;
    ensureTexture(field);
    uploadField(field, settings);
    uploadObstacle(obstacle);
    updateQuad(bounds);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, scalarTexture_);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, obstacleTexture_);

    shader_.use();
    shader_.setInt("u_scalar", 0);
    shader_.setInt("u_obstacle", 1);
    shader_.setFloat("u_min_value", static_cast<float>(lastMin_));
    shader_.setFloat("u_inv_range", static_cast<float>(1.0 / std::max(lastMax_ - lastMin_, 1.0e-12)));
    shader_.setInt("u_colormap", colormapIndex(settings.colormap));
    shader_.setInt("u_show_obstacle", settings.showObstacle ? 1 : 0);

    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void ScalarFieldRenderer::destroy() noexcept
{
    if (scalarTexture_ != 0) {
        glDeleteTextures(1, &scalarTexture_);
        scalarTexture_ = 0;
    }
    if (obstacleTexture_ != 0) {
        glDeleteTextures(1, &obstacleTexture_);
        obstacleTexture_ = 0;
    }
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
}

void ScalarFieldRenderer::ensureTexture(const Field<double>& field)
{
    const int width = static_cast<int>(field.nx());
    const int height = static_cast<int>(field.ny());
    if (width == textureWidth_ && height == textureHeight_) {
        return;
    }

    textureWidth_ = width;
    textureHeight_ = height;

    glBindTexture(GL_TEXTURE_2D, scalarTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, width, height, 0, GL_RED, GL_FLOAT, nullptr);

    glBindTexture(GL_TEXTURE_2D, obstacleTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, nullptr);
}

void ScalarFieldRenderer::uploadField(const Field<double>& field, const ScalarRenderSettings& settings)
{
    if (settings.autoScale) {
        const auto [minValue, maxValue] = finiteMinMax(field);
        lastMin_ = minValue;
        lastMax_ = maxValue;
    } else {
        lastMin_ = settings.manualMin;
        lastMax_ = settings.manualMax > settings.manualMin ? settings.manualMax : settings.manualMin + 1.0;
    }

    std::vector<float> pixels(field.size(), 0.0F);
    for (std::size_t index = 0; index < field.size(); ++index) {
        pixels[index] = static_cast<float>(field.flat(index));
    }

    glBindTexture(GL_TEXTURE_2D, scalarTexture_);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, textureWidth_, textureHeight_, GL_RED, GL_FLOAT, pixels.data());
}

void ScalarFieldRenderer::uploadObstacle(const ObstacleMask& obstacle)
{
    std::vector<unsigned char> pixels(static_cast<std::size_t>(textureWidth_ * textureHeight_), 0);
    const Grid2D& grid = obstacle.grid();
    if (static_cast<int>(grid.nx()) != textureWidth_ || static_cast<int>(grid.ny()) != textureHeight_) {
        throw std::invalid_argument("Obstacle grid must match scalar field grid");
    }

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            pixels[grid.index(i, j)] = obstacle.isSolid(i, j) ? 255 : 0;
        }
    }

    glBindTexture(GL_TEXTURE_2D, obstacleTexture_);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, textureWidth_, textureHeight_, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
}

void ScalarFieldRenderer::updateQuad(const DomainBounds& bounds)
{
    const std::array<float, 24> vertices{
        bounds.minX, bounds.minY, 0.0F, 0.0F,
        bounds.maxX, bounds.minY, 1.0F, 0.0F,
        bounds.maxX, bounds.maxY, 1.0F, 1.0F,
        bounds.minX, bounds.minY, 0.0F, 0.0F,
        bounds.maxX, bounds.maxY, 1.0F, 1.0F,
        bounds.minX, bounds.maxY, 0.0F, 1.0F,
    };

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<long>(sizeof(vertices)), vertices.data());
}

} // namespace vortex2d
