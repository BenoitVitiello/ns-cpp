#pragma once

#include "core/Obstacle.hpp"
#include "core/VectorField2D.hpp"

namespace vortex2d {

enum class BoundaryType {
    NoSlipWalls,
    LidDrivenCavity,
    InflowOutflow
};

struct BoundarySettings {
    BoundaryType type{BoundaryType::NoSlipWalls};
    double lidVelocity{1.0};
    double inletVelocity{1.0};
    bool noSlipTopBottom{false};
};

void applyNoSlipWalls(VectorField2D& velocity);
void applyLidDrivenCavity(VectorField2D& velocity, double lidVelocity);
void applyInflowOutflow(VectorField2D& velocity, double inletVelocity, bool noSlipTopBottom);
void initializeUniformInflow(VectorField2D& velocity, const ObstacleMask& obstacle, double inletVelocity);
void applyObstacleNoSlip(VectorField2D& velocity, const ObstacleMask& obstacle);
void applyBoundaryConditions(VectorField2D& velocity, const ObstacleMask& obstacle, const BoundarySettings& settings);

} // namespace vortex2d
