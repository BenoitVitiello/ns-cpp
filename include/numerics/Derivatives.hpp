#pragma once

#include "core/Field.hpp"
#include "core/VectorField2D.hpp"

namespace vortex2d {

[[nodiscard]] double derivativeX(const Field<double>& field, std::size_t i, std::size_t j);
[[nodiscard]] double derivativeY(const Field<double>& field, std::size_t i, std::size_t j);
[[nodiscard]] Vec2 gradient(const Field<double>& field, std::size_t i, std::size_t j);
[[nodiscard]] double laplacian(const Field<double>& field, std::size_t i, std::size_t j);
[[nodiscard]] double divergence(const VectorField2D& velocity, std::size_t i, std::size_t j);
[[nodiscard]] double vorticity(const VectorField2D& velocity, std::size_t i, std::size_t j);

void computeGradientMagnitude(const Field<double>& field, Field<double>& output);
void computeLaplacian(const Field<double>& field, Field<double>& output);
void computeDivergence(const VectorField2D& velocity, Field<double>& output);
void computeVorticity(const VectorField2D& velocity, Field<double>& output);

[[nodiscard]] double l2NormInterior(const Field<double>& field);

} // namespace vortex2d
