#pragma once

#include <cstddef>
#include <utility>

namespace vortex2d {

class Grid2D {
public:
    Grid2D() = default;
    Grid2D(std::size_t nx, std::size_t ny, double dx, double dy);

    [[nodiscard]] std::size_t nx() const noexcept { return nx_; }
    [[nodiscard]] std::size_t ny() const noexcept { return ny_; }
    [[nodiscard]] double dx() const noexcept { return dx_; }
    [[nodiscard]] double dy() const noexcept { return dy_; }

    [[nodiscard]] bool empty() const noexcept { return nx_ == 0 || ny_ == 0; }
    [[nodiscard]] std::size_t cellCount() const noexcept { return nx_ * ny_; }
    [[nodiscard]] double width() const noexcept { return static_cast<double>(nx_) * dx_; }
    [[nodiscard]] double height() const noexcept { return static_cast<double>(ny_) * dy_; }

    [[nodiscard]] std::size_t index(std::size_t i, std::size_t j) const;
    [[nodiscard]] bool inBounds(int i, int j) const noexcept;
    [[nodiscard]] std::size_t clampI(int i) const noexcept;
    [[nodiscard]] std::size_t clampJ(int j) const noexcept;

    [[nodiscard]] double x(std::size_t i) const noexcept;
    [[nodiscard]] double y(std::size_t j) const noexcept;
    [[nodiscard]] std::pair<double, double> cellCenter(std::size_t i, std::size_t j) const noexcept;
    [[nodiscard]] std::pair<std::size_t, std::size_t> cellAtClamped(double x, double y) const noexcept;

private:
    std::size_t nx_{0};
    std::size_t ny_{0};
    double dx_{1.0};
    double dy_{1.0};
};

} // namespace vortex2d
