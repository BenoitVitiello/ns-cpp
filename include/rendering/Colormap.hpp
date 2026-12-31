#pragma once

#include <cstdint>
#include <string_view>

namespace vortex2d {

enum class Colormap {
    Viridis,
    Plasma,
    CoolWarm,
    Coolwarm = CoolWarm,
    Grayscale,
    Inferno
};

struct Color {
    double r{0.0};
    double g{0.0};
    double b{0.0};
};

struct Rgb8 {
    std::uint8_t r{0};
    std::uint8_t g{0};
    std::uint8_t b{0};
};

[[nodiscard]] Color sampleColormap(Colormap map, double t) noexcept;
[[nodiscard]] Rgb8 toRgb8(Color color) noexcept;
[[nodiscard]] std::string_view colormapName(Colormap map) noexcept;

} // namespace vortex2d
