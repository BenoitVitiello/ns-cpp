#include "numerics/PoissonSolver.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace vortex2d {

namespace {

void enforceDirichletBoundary(Field<double>& solution)
{
    const auto& grid = solution.grid();
    if (grid.empty()) {
        return;
    }

    for (std::size_t i = 0; i < grid.nx(); ++i) {
        solution(i, 0) = 0.0;
        solution(i, grid.ny() - 1) = 0.0;
    }
    for (std::size_t j = 0; j < grid.ny(); ++j) {
        solution(0, j) = 0.0;
        solution(grid.nx() - 1, j) = 0.0;
    }
}

void enforceExternalFlowBoundary(Field<double>& solution)
{
    const auto& grid = solution.grid();
    if (grid.empty()) {
        return;
    }

    if (grid.nx() > 1) {
        for (std::size_t j = 0; j < grid.ny(); ++j) {
            solution(0, j) = solution(1, j);
            solution(grid.nx() - 1, j) = 0.0;
        }
    }

    if (grid.ny() > 1) {
        for (std::size_t i = 0; i < grid.nx(); ++i) {
            solution(i, 0) = solution(i, 1);
            solution(i, grid.ny() - 1) = solution(i, grid.ny() - 2);
        }
    }

    if (grid.nx() > 1) {
        for (std::size_t j = 0; j < grid.ny(); ++j) {
            solution(grid.nx() - 1, j) = 0.0;
        }
    }
}

void enforcePressureBoundary(Field<double>& solution, PoissonBoundaryMode mode)
{
    switch (mode) {
    case PoissonBoundaryMode::DirichletZero:
        enforceDirichletBoundary(solution);
        break;
    case PoissonBoundaryMode::ExternalFlow:
        enforceExternalFlowBoundary(solution);
        break;
    }
}

double jacobiUpdate(const Field<double>& rhs, const Field<double>& current, std::size_t i, std::size_t j)
{
    const auto& grid = rhs.grid();
    const double dx2 = grid.dx() * grid.dx();
    const double dy2 = grid.dy() * grid.dy();
    const double numerator = dy2 * (current(i + 1, j) + current(i - 1, j)) +
                             dx2 * (current(i, j + 1) + current(i, j - 1)) -
                             rhs(i, j) * dx2 * dy2;
    return numerator / (2.0 * (dx2 + dy2));
}

} // namespace

PoissonSolver::PoissonSolver(PoissonConfig config) : config_(std::move(config)) {}

PoissonStats PoissonSolver::solve(const Field<double>& rhs, Field<double>& solution) const
{
    const auto& grid = rhs.grid();
    if (solution.grid().nx() != grid.nx() || solution.grid().ny() != grid.ny() ||
        solution.grid().dx() != grid.dx() || solution.grid().dy() != grid.dy()) {
        solution.resize(grid, 0.0);
    }
    if (grid.nx() < 3 || grid.ny() < 3) {
        return {};
    }

    enforcePressureBoundary(solution, config_.boundaryMode);

    PoissonStats stats{};
    stats.initialResidual = residualL2(rhs, solution);
    stats.finalResidual = stats.initialResidual;
    constexpr std::size_t checkEvery = 10;
    stats.residualHistory.reserve(config_.maxIterations / checkEvery + 2);
    stats.residualHistory.push_back(stats.initialResidual);

    if (stats.initialResidual <= config_.tolerance) {
        stats.converged = true;
        return stats;
    }

    Field<double> next;
    if (config_.method == PoissonMethod::Jacobi) {
        next = solution;
    }

    for (std::size_t iter = 0; iter < config_.maxIterations; ++iter) {
        switch (config_.method) {
        case PoissonMethod::Jacobi:
            enforcePressureBoundary(next, config_.boundaryMode);
            for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
                for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
                    next(i, j) = jacobiUpdate(rhs, solution, i, j);
                }
            }
            solution.swap(next);
            break;

        case PoissonMethod::GaussSeidel:
            for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
                for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
                    solution(i, j) = jacobiUpdate(rhs, solution, i, j);
                }
            }
            break;

        case PoissonMethod::SOR:
            for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
                for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
                    const double gs = jacobiUpdate(rhs, solution, i, j);
                    solution(i, j) += config_.omega * (gs - solution(i, j));
                }
            }
            break;
        }

        enforcePressureBoundary(solution, config_.boundaryMode);
        stats.iterations = iter + 1;

        if ((iter + 1) % checkEvery == 0 || iter + 1 == config_.maxIterations) {
            stats.finalResidual = residualL2(rhs, solution);
            stats.residualHistory.push_back(stats.finalResidual);
            if (stats.finalResidual <= config_.tolerance) {
                stats.converged = true;
                break;
            }
        }
    }

    return stats;
}

double PoissonSolver::residualL2(const Field<double>& rhs, const Field<double>& solution) const
{
    const auto& grid = rhs.grid();
    if (solution.grid().nx() != grid.nx() || solution.grid().ny() != grid.ny() ||
        solution.grid().dx() != grid.dx() || solution.grid().dy() != grid.dy()) {
        throw std::invalid_argument("Poisson residual requires matching grids");
    }
    if (grid.nx() <= 2 || grid.ny() <= 2) {
        return 0.0;
    }

    const double dx2 = grid.dx() * grid.dx();
    const double dy2 = grid.dy() * grid.dy();
    double sum = 0.0;
    std::size_t count = 0;

    for (std::size_t j = 1; j + 1 < grid.ny(); ++j) {
        for (std::size_t i = 1; i + 1 < grid.nx(); ++i) {
            const double lap =
                (solution(i + 1, j) - 2.0 * solution(i, j) + solution(i - 1, j)) / dx2 +
                (solution(i, j + 1) - 2.0 * solution(i, j) + solution(i, j - 1)) / dy2;
            const double residual = lap - rhs(i, j);
            sum += residual * residual;
            ++count;
        }
    }

    return std::sqrt(sum / static_cast<double>(count));
}

} // namespace vortex2d
