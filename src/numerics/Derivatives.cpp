#include "numerics/Derivatives.hpp"

#include <cmath>
#include <stdexcept>

namespace vortex2d {

namespace {

void ensureSameGrid(const Field<double>& field, Field<double>& output)
{
    if (output.grid().nx() != field.grid().nx() || output.grid().ny() != field.grid().ny()) {
        output.resize(field.grid(), 0.0);
    }
}

double valueAtClamped(const Field<double>& field, int i, int j)
{
    const auto& grid = field.grid();
    return field(grid.clampI(i), grid.clampJ(j));
}

} // namespace

double derivativeX(const Field<double>& field, std::size_t i, std::size_t j)
{
    const auto& grid = field.grid();
    if (grid.nx() < 2) {
        return 0.0;
    }
    if (i == 0) {
        return (field(1, j) - field(0, j)) / grid.dx();
    }
    if (i + 1 == grid.nx()) {
        return (field(i, j) - field(i - 1, j)) / grid.dx();
    }
    return (field(i + 1, j) - field(i - 1, j)) / (2.0 * grid.dx());
}

double derivativeY(const Field<double>& field, std::size_t i, std::size_t j)
{
    const auto& grid = field.grid();
    if (grid.ny() < 2) {
        return 0.0;
    }
    if (j == 0) {
        return (field(i, 1) - field(i, 0)) / grid.dy();
    }
    if (j + 1 == grid.ny()) {
        return (field(i, j) - field(i, j - 1)) / grid.dy();
    }
    return (field(i, j + 1) - field(i, j - 1)) / (2.0 * grid.dy());
}

Vec2 gradient(const Field<double>& field, std::size_t i, std::size_t j)
{
    return {derivativeX(field, i, j), derivativeY(field, i, j)};
}

double laplacian(const Field<double>& field, std::size_t i, std::size_t j)
{
    const auto& grid = field.grid();
    const double center = field(i, j);
    const auto ii = static_cast<int>(i);
    const auto jj = static_cast<int>(j);
    const double d2x = (valueAtClamped(field, ii + 1, jj) - 2.0 * center + valueAtClamped(field, ii - 1, jj)) /
                       (grid.dx() * grid.dx());
    const double d2y = (valueAtClamped(field, ii, jj + 1) - 2.0 * center + valueAtClamped(field, ii, jj - 1)) /
                       (grid.dy() * grid.dy());
    return d2x + d2y;
}

double divergence(const VectorField2D& velocity, std::size_t i, std::size_t j)
{
    return derivativeX(velocity.u(), i, j) + derivativeY(velocity.v(), i, j);
}

double vorticity(const VectorField2D& velocity, std::size_t i, std::size_t j)
{
    return derivativeX(velocity.v(), i, j) - derivativeY(velocity.u(), i, j);
}

void computeGradientMagnitude(const Field<double>& field, Field<double>& output)
{
    ensureSameGrid(field, output);
    const auto& grid = field.grid();
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const Vec2 g = gradient(field, i, j);
            output(i, j) = std::hypot(g.x, g.y);
        }
    }
}

void computeLaplacian(const Field<double>& field, Field<double>& output)
{
    ensureSameGrid(field, output);
    const auto& grid = field.grid();
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            output(i, j) = laplacian(field, i, j);
        }
    }
}

void computeDivergence(const VectorField2D& velocity, Field<double>& output)
{
    if (output.grid().nx() != velocity.grid().nx() || output.grid().ny() != velocity.grid().ny()) {
        output.resize(velocity.grid(), 0.0);
    }
    const auto& grid = velocity.grid();
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            output(i, j) = divergence(velocity, i, j);
        }
    }
}

void computeVorticity(const VectorField2D& velocity, Field<double>& output)
{
    if (output.grid().nx() != velocity.grid().nx() || output.grid().ny() != velocity.grid().ny()) {
        output.resize(velocity.grid(), 0.0);
    }
    const auto& grid = velocity.grid();
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            output(i, j) = vorticity(velocity, i, j);
        }
    }
}

double l2NormInterior(const Field<double>& field)
{
    const auto& grid = field.grid();
    if (grid.nx() <= 2 || grid.ny() <= 2) {
        return 0.0;
    }

    double sum = 0.0;
    std::size_t count = 0;
    for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
            sum += field(i, j) * field(i, j);
            ++count;
        }
    }
    return std::sqrt(sum / static_cast<double>(count));
}

} // namespace vortex2d
