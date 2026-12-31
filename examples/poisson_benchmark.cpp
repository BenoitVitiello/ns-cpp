#include "numerics/PoissonSolver.hpp"

#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numbers>
#include <utility>

using namespace vortex2d;

// Match the pressure stencil's boundary indices with x,y = 0,1.
int main()
{
    constexpr auto pi = std::numbers::pi;
    constexpr std::array methods = {
        std::pair{"Jacobi", PoissonMethod::Jacobi},
        std::pair{"Gauss-Seidel", PoissonMethod::GaussSeidel},
        std::pair{"SOR", PoissonMethod::SOR}
    };
    bool passed = true;
    std::cout << "method,n,iterations,rms_residual,rms_error\n" << std::scientific << std::setprecision(6);
    for (const auto& [name, method] : methods) {
        double previous = 0.0;
        for (const std::size_t n : {17u, 33u, 65u}) {
            const double h = 1.0 / static_cast<double>(n - 1);
            const Grid2D grid(n, n, h, h);
            Field<double> exact(grid, 0.0), rhs(grid, 0.0), solution(grid, 0.0);
            for (std::size_t j = 1; j < n - 1; ++j) {
                for (std::size_t i = 1; i < n - 1; ++i) {
                    exact(i,j) = std::sin(i*h*pi) * std::sin(j*h*pi);
                    rhs(i,j) = -2*pi*pi * exact(i,j);
                }
            }
            const PoissonSolver solver({method, 25000, 1e-8, 1.85});
            const auto stats = solver.solve(rhs, solution);
            double sum = 0.0;
            for (std::size_t j = 1; j < n - 1; ++j) {
                for (std::size_t i = 1; i < n - 1; ++i) {
                    const double diff = exact(i,j) - solution(i,j);
                    sum += diff * diff;
                }
            }
            const double rms = std::sqrt(sum) / static_cast<double>(n - 2);
            std::cout << name << ',' << n << ',' << stats.iterations << ','
                      << stats.finalResidual << ',' << rms << '\n';
            if (!stats.converged || !(rms > 0 && rms < 0.002) ||
                (previous > 0 && !(previous/rms > 3.8 && previous/rms < 4.4))) {
                passed = false;
            }
            previous = rms;
        }
    }
    return passed ? 0 : 1;
}
