#pragma once

#include "core/Field.hpp"
#include "core/VectorField2D.hpp"

#include <cstddef>

namespace vortex2d {

void diffuseScalar(const Field<double>& source,
                   double diffusivity,
                   double dt,
                   std::size_t iterations,
                   Field<double>& destination);

void diffuseVelocity(const VectorField2D& source,
                     double viscosity,
                     double dt,
                     std::size_t iterations,
                     VectorField2D& destination);

} // namespace vortex2d
