#include "core/Solver.hpp"

#include <iostream>

using namespace vortex2d;

int main()
{
    const Grid2D grid(128, 80, 1.0 / 128.0, 1.0 / 80.0);
    Solver solver(grid);
    solver.configureScenario(Scenario::InteractiveSmoke);

    // Keep the first backtrace inside the one-cell-wide injection.
    for (int step = 0; step < 20; ++step) {
        solver.step(1.0 / 300.0);
    }

    double dyeMass = 0.0;
    for (double value : solver.dye().data()) {
        dyeMass += value;
    }

    std::cout << "smoke: sum of dye values = " << dyeMass
              << ", max |u| = " << solver.velocity().maxMagnitude() << '\n';
    return 0;
}
