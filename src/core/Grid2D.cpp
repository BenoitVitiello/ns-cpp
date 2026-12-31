#include "core/Grid2D.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace vortex2d {

Grid2D::Grid2D(std::size_t nx, std::size_t ny, double dx, double dy)
    : nx_(nx), ny_(ny), dx_(dx), dy_(dy)
{
    if (nx == 0 || ny == 0) {
        throw std::invalid_argument("Grid2D dimensions must be nonzero");
    }
    if (dx <= 0.0 || dy <= 0.0) {
        throw std::invalid_argument("Grid2D spacing must be positive");
    }
}

std::size_t Grid2D::index(std::size_t i, std::size_t j) const
{
    if (i >= nx_ || j >= ny_) {
        throw std::out_of_range("Grid2D index out of bounds");
    }
    return j * nx_ + i;
}

bool Grid2D::inBounds(int i, int j) const noexcept
{
    return i >= 0 && j >= 0 && static_cast<std::size_t>(i) < nx_ && static_cast<std::size_t>(j) < ny_;
}

std::size_t Grid2D::clampI(int i) const noexcept
{
    if (nx_ == 0) {
        return 0;
    }
    return static_cast<std::size_t>(std::clamp(i, 0, static_cast<int>(nx_ - 1)));
}

std::size_t Grid2D::clampJ(int j) const noexcept
{
    if (ny_ == 0) {
        return 0;
    }
    return static_cast<std::size_t>(std::clamp(j, 0, static_cast<int>(ny_ - 1)));
}

double Grid2D::x(std::size_t i) const noexcept
{
    return (static_cast<double>(i) + 0.5) * dx_;
}

double Grid2D::y(std::size_t j) const noexcept
{
    return (static_cast<double>(j) + 0.5) * dy_;
}

std::pair<double, double> Grid2D::cellCenter(std::size_t i, std::size_t j) const noexcept
{
    return {x(i), y(j)};
}

std::pair<std::size_t, std::size_t> Grid2D::cellAtClamped(double xCoord, double yCoord) const noexcept
{
    const int i = static_cast<int>(std::floor(xCoord / dx_));
    const int j = static_cast<int>(std::floor(yCoord / dy_));
    return {clampI(i), clampJ(j)};
}

} // namespace vortex2d
