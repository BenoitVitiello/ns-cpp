#include "core/Solver.hpp"
#include "numerics/Derivatives.hpp"

#include <iostream>

using namespace vortex2d;

int main()
{
    const Grid2D grid(96, 96, 1.0 / 96.0, 1.0 / 96.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::LidDrivenCavity);
    solver.parameters().lidVelocity = 1.0;
    solver.parameters().viscosity = 1.0e-3;

    for (int step = 0; step < 10; ++step) {
        solver.step(1.0 / 120.0);
    }

    std::cout << "lid-driven cavity: max |u| = " << solver.velocity().maxMagnitude()
              << ", divergence L2 = " << l2NormInterior(solver.divergence()) << '\n';
    return 0;
}
