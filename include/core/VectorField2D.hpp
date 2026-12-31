#pragma once

#include "core/Field.hpp"

namespace vortex2d {

struct Vec2 {
    double x{0.0};
    double y{0.0};
};

[[nodiscard]] double norm(Vec2 value) noexcept;

class VectorField2D {
public:
    VectorField2D() = default;
    explicit VectorField2D(const Grid2D& grid);

    void resize(const Grid2D& grid);

    [[nodiscard]] const Grid2D& grid() const noexcept { return grid_; }
    [[nodiscard]] std::size_t nx() const noexcept { return grid_.nx(); }
    [[nodiscard]] std::size_t ny() const noexcept { return grid_.ny(); }

    [[nodiscard]] Field<double>& u() noexcept { return u_; }
    [[nodiscard]] const Field<double>& u() const noexcept { return u_; }
    [[nodiscard]] Field<double>& v() noexcept { return v_; }
    [[nodiscard]] const Field<double>& v() const noexcept { return v_; }

    [[nodiscard]] Vec2 sampleClamped(double x, double y) const;
    [[nodiscard]] Field<double> magnitude() const;
    [[nodiscard]] double maxMagnitude() const;

    void fill(double uValue, double vValue);
    void swap(VectorField2D& other) noexcept;

private:
    Grid2D grid_{};
    Field<double> u_{};
    Field<double> v_{};
};

} // namespace vortex2d
