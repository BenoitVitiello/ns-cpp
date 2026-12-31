#pragma once

#include "core/Field.hpp"
#include "core/VectorField2D.hpp"

namespace vortex2d {

void advectScalar(const Field<double>& source, const VectorField2D& velocity, double dt, Field<double>& destination);
void advectVelocity(const VectorField2D& source, const VectorField2D& velocity, double dt, VectorField2D& destination);

} // namespace vortex2d
