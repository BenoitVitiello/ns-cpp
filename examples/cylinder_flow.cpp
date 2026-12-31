#include "core/Solver.hpp"

#include <iostream>

using namespace vortex2d;

int main()
{
    const Grid2D grid(160, 96, 1.0 / 160.0, 1.0 / 96.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::CylinderFlow);

    for (int step = 0; step < 10; ++step) {
        solver.step(1.0 / 240.0);
    }

    std::cout << "cylinder flow: solid cells = " << solver.obstacle().solidCount()
              << ", max |u| = " << solver.velocity().maxMagnitude() << '\n';
    return 0;
}
