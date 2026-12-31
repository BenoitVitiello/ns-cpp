#pragma once

#include "core/Grid2D.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vortex2d {

template <typename T>
class Field {
public:
    Field() = default;

    explicit Field(const Grid2D& grid, const T& initialValue = T{})
        : grid_(grid), values_(grid.cellCount(), initialValue) {}

    void resize(const Grid2D& grid, const T& initialValue = T{})
    {
        grid_ = grid;
        values_.assign(grid.cellCount(), initialValue);
    }

    [[nodiscard]] const Grid2D& grid() const noexcept { return grid_; }
    [[nodiscard]] std::size_t nx() const noexcept { return grid_.nx(); }
    [[nodiscard]] std::size_t ny() const noexcept { return grid_.ny(); }
    [[nodiscard]] bool empty() const noexcept { return values_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return values_.size(); }

    [[nodiscard]] T& operator()(std::size_t i, std::size_t j)
    {
        return values_.at(grid_.index(i, j));
    }

    [[nodiscard]] const T& operator()(std::size_t i, std::size_t j) const
    {
        return values_.at(grid_.index(i, j));
    }

    [[nodiscard]] T& flat(std::size_t index) { return values_.at(index); }
    [[nodiscard]] const T& flat(std::size_t index) const { return values_.at(index); }

    [[nodiscard]] std::vector<T>& data() noexcept { return values_; }
    [[nodiscard]] const std::vector<T>& data() const noexcept { return values_; }

    void fill(const T& value)
    {
        std::fill(values_.begin(), values_.end(), value);
    }

    void swap(Field& other) noexcept
    {
        using std::swap;
        swap(grid_, other.grid_);
        swap(values_, other.values_);
    }

    [[nodiscard]] T sampleClamped(double x, double y) const
    {
        if (grid_.empty()) {
            throw std::logic_error("Cannot sample an empty Field");
        }

        const double gx = std::clamp(x / grid_.dx() - 0.5, 0.0, static_cast<double>(grid_.nx() - 1));
        const double gy = std::clamp(y / grid_.dy() - 0.5, 0.0, static_cast<double>(grid_.ny() - 1));

        const auto i0 = static_cast<std::size_t>(std::floor(gx));
        const auto j0 = static_cast<std::size_t>(std::floor(gy));
        const std::size_t i1 = std::min(i0 + 1, grid_.nx() - 1);
        const std::size_t j1 = std::min(j0 + 1, grid_.ny() - 1);

        const double tx = gx - static_cast<double>(i0);
        const double ty = gy - static_cast<double>(j0);

        const double v00 = static_cast<double>((*this)(i0, j0));
        const double v10 = static_cast<double>((*this)(i1, j0));
        const double v01 = static_cast<double>((*this)(i0, j1));
        const double v11 = static_cast<double>((*this)(i1, j1));

        const double vx0 = (1.0 - tx) * v00 + tx * v10;
        const double vx1 = (1.0 - tx) * v01 + tx * v11;
        return static_cast<T>((1.0 - ty) * vx0 + ty * vx1);
    }

private:
    Grid2D grid_{};
    std::vector<T> values_{};
};

} // namespace vortex2d
