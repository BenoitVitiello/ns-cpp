#include "rendering/Colormap.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace vortex2d {

namespace {

struct Stop {
    double t;
    Color color;
};

using Stops = std::array<Stop, 5>;

Color interpolate(const Stops& stops, double t) noexcept
{
    const double x = std::clamp(t, 0.0, 1.0);
    for (std::size_t k = 0; k + 1 < stops.size(); ++k) {
        if (x <= stops[k + 1].t) {
            const double local = (x - stops[k].t) / (stops[k + 1].t - stops[k].t);
            return {
                (1.0 - local) * stops[k].color.r + local * stops[k + 1].color.r,
                (1.0 - local) * stops[k].color.g + local * stops[k + 1].color.g,
                (1.0 - local) * stops[k].color.b + local * stops[k + 1].color.b,
            };
        }
    }
    return stops.back().color;
}

} // namespace

Color sampleColormap(Colormap map, double t) noexcept
{
    static constexpr Stops viridis{{
        {0.00, {0.267, 0.005, 0.329}},
        {0.25, {0.230, 0.322, 0.545}},
        {0.50, {0.128, 0.567, 0.551}},
        {0.75, {0.369, 0.789, 0.383}},
        {1.00, {0.993, 0.906, 0.144}},
    }};

    static constexpr Stops plasma{{
        {0.00, {0.050, 0.030, 0.528}},
        {0.25, {0.494, 0.012, 0.658}},
        {0.50, {0.798, 0.280, 0.470}},
        {0.75, {0.973, 0.586, 0.252}},
        {1.00, {0.940, 0.975, 0.131}},
    }};

    static constexpr Stops coolwarm{{
        {0.00, {0.230, 0.299, 0.754}},
        {0.25, {0.554, 0.690, 0.996}},
        {0.50, {0.865, 0.865, 0.865}},
        {0.75, {0.957, 0.598, 0.477}},
        {1.00, {0.706, 0.016, 0.150}},
    }};

    static constexpr Stops inferno{{
        {0.00, {0.001, 0.000, 0.014}},
        {0.25, {0.342, 0.062, 0.429}},
        {0.50, {0.735, 0.216, 0.330}},
        {0.75, {0.978, 0.557, 0.034}},
        {1.00, {0.988, 0.998, 0.645}},
    }};

    switch (map) {
    case Colormap::Viridis:
        return interpolate(viridis, t);
    case Colormap::Plasma:
        return interpolate(plasma, t);
    case Colormap::CoolWarm:
        return interpolate(coolwarm, t);
    case Colormap::Grayscale:
        return {std::clamp(t, 0.0, 1.0), std::clamp(t, 0.0, 1.0), std::clamp(t, 0.0, 1.0)};
    case Colormap::Inferno:
        return interpolate(inferno, t);
    }
    return {0.0, 0.0, 0.0};
}

Rgb8 toRgb8(Color color) noexcept
{
    auto channel = [](double value) {
        return static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0, 1.0) * 255.0));
    };
    return {channel(color.r), channel(color.g), channel(color.b)};
}

std::string_view colormapName(Colormap map) noexcept
{
    switch (map) {
    case Colormap::Viridis:
        return "viridis";
    case Colormap::Plasma:
        return "plasma";
    case Colormap::CoolWarm:
        return "coolwarm";
    case Colormap::Grayscale:
        return "grayscale";
    case Colormap::Inferno:
        return "inferno";
    }
    return "unknown";
}

} // namespace vortex2d
