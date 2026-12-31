#include "core/Field.hpp"
#include "rendering/Colormap.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>

using namespace vortex2d;

namespace {

bool writePpm(const Field<double>& field, const std::filesystem::path& path)
{
    auto [minIt, maxIt] = std::minmax_element(field.data().begin(), field.data().end());
    const double minValue = *minIt;
    const double maxValue = *maxIt;
    const double scale = maxValue > minValue ? 1.0 / (maxValue - minValue) : 1.0;

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }
    out << "P6\n" << field.nx() << ' ' << field.ny() << "\n255\n";

    for (std::size_t jj = 0; jj < field.ny(); ++jj) {
        const std::size_t j = field.ny() - 1 - jj;
        for (std::size_t i = 0; i < field.nx(); ++i) {
            const double t = (field(i, j) - minValue) * scale;
            const Rgb8 rgb = toRgb8(sampleColormap(Colormap::Viridis, t));
            out.write(reinterpret_cast<const char*>(&rgb), sizeof(Rgb8));
        }
    }
    out.close();
    return static_cast<bool>(out);
}

} // namespace

int main(int argc, char** argv)
{
    const std::filesystem::path output = argc > 1 ? argv[1] : "scalar_field.ppm";

    const Grid2D grid(512, 320, 1.0 / 512.0, 1.0 / 320.0);
    Field<double> scalar(grid, 0.0);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = grid.x(i);
            const double y = grid.y(j);
            const double vortexA = std::exp(-90.0 * ((x - 0.35) * (x - 0.35) + (y - 0.55) * (y - 0.55)));
            const double vortexB = std::exp(-70.0 * ((x - 0.68) * (x - 0.68) + (y - 0.38) * (y - 0.38)));
            const double wave = 0.25 * std::sin(10.0 * x + 6.0 * y);
            scalar(i, j) = vortexA - 0.85 * vortexB + wave;
        }
    }

    if (!writePpm(scalar, output)) {
        std::cerr << "Failed to write scalar field visualization to " << output << '\n';
        return 1;
    }
    std::cout << "Wrote scalar field visualization to " << output << '\n';
    return 0;
}
