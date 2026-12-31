#include "core/Solver.hpp"

#include <iomanip>
#include <iostream>

using namespace vortex2d;

int main()
{
    const Grid2D grid(160, 80, 2.0 / 160, 1.0 / 80);
    Solver solver(grid);
    solver.configureScenario(Scenario::CylinderFlow);
    for (int step = 0; step < 300; ++step) {
        solver.step(1.0 / 300);
    }
    std::cout << "x,y,u,v,vorticity,solid\n" << std::setprecision(12);
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            std::cout << grid.x(i) << ',' << grid.y(j) << ','
                      << solver.velocity().u()(i,j) << ',' << solver.velocity().v()(i,j) << ','
                      << solver.vorticity()(i,j) << ',' << solver.obstacle().isSolid(i,j) << '\n';
        }
    }
    return std::cout ? 0 : 1;
}
