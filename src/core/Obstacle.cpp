#include "core/Obstacle.hpp"

#include <algorithm>
#include <cmath>

namespace vortex2d {

ObstacleMask::ObstacleMask(const Grid2D& grid)
{
    resize(grid);
}

void ObstacleMask::resize(const Grid2D& grid)
{
    solid_.resize(grid, 0);
}

void ObstacleMask::clear()
{
    solid_.fill(0);
}

bool ObstacleMask::isSolid(std::size_t i, std::size_t j) const
{
    return solid_(i, j) != 0;
}

void ObstacleMask::setSolid(std::size_t i, std::size_t j, bool solid)
{
    solid_(i, j) = solid ? 1 : 0;
}

std::size_t ObstacleMask::solidCount() const
{
    return static_cast<std::size_t>(std::count(solid_.data().begin(), solid_.data().end(), static_cast<unsigned char>(1)));
}

void ObstacleMask::addCircle(double centerX, double centerY, double radius)
{
    const double radiusSquared = radius * radius;
    const auto& grid = solid_.grid();
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double dx = grid.x(i) - centerX;
            const double dy = grid.y(j) - centerY;
            if (dx * dx + dy * dy <= radiusSquared) {
                setSolid(i, j, true);
            }
        }
    }
}

void ObstacleMask::addRectangle(double minX, double minY, double maxX, double maxY)
{
    const auto& grid = solid_.grid();
    const double x0 = std::min(minX, maxX);
    const double x1 = std::max(minX, maxX);
    const double y0 = std::min(minY, maxY);
    const double y1 = std::max(minY, maxY);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double x = grid.x(i);
            const double y = grid.y(j);
            if (x >= x0 && x <= x1 && y >= y0 && y <= y1) {
                setSolid(i, j, true);
            }
        }
    }
}

void ObstacleMask::addNacaAirfoil(double centerX,
                                  double centerY,
                                  double chord,
                                  double thicknessRatio,
                                  double angleRadians)
{
    const auto& grid = solid_.grid();
    const double c = std::max(chord, 1.0e-12);
    const double t = std::clamp(thicknessRatio, 0.01, 0.40);
    const double ca = std::cos(angleRadians);
    const double sa = std::sin(angleRadians);

    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            const double dx = grid.x(i) - centerX;
            const double dy = grid.y(j) - centerY;

            const double xLocal = ca * dx + sa * dy;
            const double yLocal = -sa * dx + ca * dy;
            const double xi = xLocal / c + 0.5;

            if (xi < 0.0 || xi > 1.0) {
                continue;
            }

            const double sqrtXi = std::sqrt(std::max(xi, 0.0));
            const double thickness =
                5.0 * t * c *
                (0.2969 * sqrtXi - 0.1260 * xi - 0.3516 * xi * xi + 0.2843 * xi * xi * xi -
                 0.1015 * xi * xi * xi * xi);

            if (std::abs(yLocal) <= thickness) {
                setSolid(i, j, true);
            }
        }
    }
}

} // namespace vortex2d
