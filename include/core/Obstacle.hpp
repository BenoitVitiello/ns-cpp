#pragma once

#include "core/Field.hpp"

#include <cstddef>

namespace vortex2d {

class ObstacleMask {
public:
    ObstacleMask() = default;
    explicit ObstacleMask(const Grid2D& grid);

    void resize(const Grid2D& grid);
    void clear();

    [[nodiscard]] const Grid2D& grid() const noexcept { return solid_.grid(); }
    [[nodiscard]] bool isSolid(std::size_t i, std::size_t j) const;
    void setSolid(std::size_t i, std::size_t j, bool solid);
    [[nodiscard]] std::size_t solidCount() const;

    void addCircle(double centerX, double centerY, double radius);
    void addRectangle(double minX, double minY, double maxX, double maxY);
    void addNacaAirfoil(double centerX, double centerY, double chord, double thicknessRatio, double angleRadians);

private:
    Field<unsigned char> solid_{};
};

} // namespace vortex2d
