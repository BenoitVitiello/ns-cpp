#pragma once

#include "core/Field.hpp"
#include "core/Obstacle.hpp"
#include "core/VectorField2D.hpp"
#include "numerics/PoissonSolver.hpp"

namespace vortex2d {

struct ProjectionStats {
    double divergenceBefore{0.0};
    double divergenceAfter{0.0};
    PoissonStats poisson{};
};

struct ProjectionConfig {
    PoissonConfig poisson{};
    const ObstacleMask* obstacle{nullptr};
};

ProjectionStats projectVelocity(VectorField2D& velocity,
                                Field<double>& pressure,
                                Field<double>& divergenceField,
                                double dt,
                                const ProjectionConfig& config = {});

} // namespace vortex2d
