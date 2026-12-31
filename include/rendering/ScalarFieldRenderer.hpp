#pragma once

#include "core/Field.hpp"
#include "core/Obstacle.hpp"
#include "rendering/Colormap.hpp"
#include "rendering/Shader.hpp"

#include <filesystem>

namespace vortex2d {

enum class ScalarVisualizationMode {
    Dye,
    Vorticity,
    Pressure,
    VelocityMagnitude,
    VelocityMagnitudeFixed,
    Divergence,
    VerticalVelocity
};

using ScalarVisualization = ScalarVisualizationMode;

struct DomainBounds {
    float minX{-1.0F};
    float maxX{1.0F};
    float minY{-1.0F};
    float maxY{1.0F};
};

struct ScalarRenderSettings {
    ScalarVisualizationMode mode{ScalarVisualizationMode::Vorticity};
    Colormap colormap{Colormap::CoolWarm};
    bool autoScale{true};
    bool showObstacle{true};
    double manualMin{-1.0};
    double manualMax{1.0};
};

class ScalarFieldRenderer {
public:
    ScalarFieldRenderer() = default;
    ScalarFieldRenderer(const ScalarFieldRenderer&) = delete;
    ScalarFieldRenderer& operator=(const ScalarFieldRenderer&) = delete;
    ScalarFieldRenderer(ScalarFieldRenderer&& other) noexcept;
    ScalarFieldRenderer& operator=(ScalarFieldRenderer&& other) noexcept;
    ~ScalarFieldRenderer();

    void initialize(const std::filesystem::path& shaderDirectory);
    void render(const Field<double>& field,
                const ObstacleMask& obstacle,
                const DomainBounds& bounds,
                const ScalarRenderSettings& settings);

    void setColormap(Colormap map) noexcept { colormap_ = map; }
    [[nodiscard]] Colormap colormap() const noexcept { return colormap_; }
    [[nodiscard]] double lastMin() const noexcept { return lastMin_; }
    [[nodiscard]] double lastMax() const noexcept { return lastMax_; }

private:
    void destroy() noexcept;
    void ensureTexture(const Field<double>& field);
    void uploadField(const Field<double>& field, const ScalarRenderSettings& settings);
    void uploadObstacle(const ObstacleMask& obstacle);
    void updateQuad(const DomainBounds& bounds);

    unsigned int vao_{0};
    unsigned int vbo_{0};
    unsigned int scalarTexture_{0};
    unsigned int obstacleTexture_{0};
    Shader shader_{};
    int textureWidth_{0};
    int textureHeight_{0};
    double lastMin_{0.0};
    double lastMax_{1.0};
    Colormap colormap_{Colormap::Viridis};
};

} // namespace vortex2d
