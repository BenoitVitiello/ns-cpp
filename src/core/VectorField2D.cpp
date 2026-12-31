#include "core/VectorField2D.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace vortex2d {

double norm(Vec2 value) noexcept
{
    return std::hypot(value.x, value.y);
}

VectorField2D::VectorField2D(const Grid2D& grid)
{
    resize(grid);
}

void VectorField2D::resize(const Grid2D& grid)
{
    grid_ = grid;
    u_.resize(grid, 0.0);
    v_.resize(grid, 0.0);
}

Vec2 VectorField2D::sampleClamped(double x, double y) const
{
    return {u_.sampleClamped(x, y), v_.sampleClamped(x, y)};
}

Field<double> VectorField2D::magnitude() const
{
    Field<double> result(grid_, 0.0);
    for (std::size_t j = 0; j < grid_.ny(); ++j) {
        for (std::size_t i = 0; i < grid_.nx(); ++i) {
            result(i, j) = std::hypot(u_(i, j), v_(i, j));
        }
    }
    return result;
}

double VectorField2D::maxMagnitude() const
{
    double maxValue = 0.0;
    for (std::size_t j = 0; j < grid_.ny(); ++j) {
        for (std::size_t i = 0; i < grid_.nx(); ++i) {
            maxValue = std::max(maxValue, std::hypot(u_(i, j), v_(i, j)));
        }
    }
    return maxValue;
}

void VectorField2D::fill(double uValue, double vValue)
{
    u_.fill(uValue);
    v_.fill(vValue);
}

void VectorField2D::swap(VectorField2D& other) noexcept
{
    using std::swap;
    swap(grid_, other.grid_);
    u_.swap(other.u_);
    v_.swap(other.v_);
}

} // namespace vortex2d
