#include "rendering/Colormap.hpp"

#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace vortex2d;

TEST_CASE("Colormap samples clamp to the endpoint colors", "[colormap]")
{
    for (const auto map : {Colormap::Viridis, Colormap::Plasma, Colormap::Inferno,
                           Colormap::CoolWarm, Colormap::Grayscale}) {
        for (const double endpoint : {0.0, 1.0}) {
            const Color expected = sampleColormap(map, endpoint);
            const Color actual = sampleColormap(map, endpoint == 0.0 ? -1.0 : 2.0);
            REQUIRE(actual.r == expected.r);
            REQUIRE(actual.g == expected.g);
            REQUIRE(actual.b == expected.b);
        }
    }
}

TEST_CASE("RGB conversion clamps and rounds each channel", "[colormap]")
{
    const Rgb8 rgb = toRgb8({-0.1, 0.5, 1.1});
    REQUIRE(rgb.r == 0);
    REQUIRE(rgb.g == 128);
    REQUIRE(rgb.b == 255);
}

TEST_CASE("Colormap names are stable", "[colormap]")
{
    REQUIRE(std::string(colormapName(Colormap::Viridis)) == "viridis");
    REQUIRE(std::string(colormapName(Colormap::Plasma)) == "plasma");
    REQUIRE(std::string(colormapName(Colormap::CoolWarm)) == "coolwarm");
    REQUIRE(std::string(colormapName(Colormap::Grayscale)) == "grayscale");
    REQUIRE(std::string(colormapName(Colormap::Inferno)) == "inferno");
}
