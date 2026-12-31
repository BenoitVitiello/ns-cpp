#pragma once

#include "core/Field.hpp"

#include <cstddef>
#include <vector>

namespace vortex2d {

enum class PoissonMethod {
    Jacobi,
    GaussSeidel,
    SOR
};

enum class PoissonBoundaryMode {
    DirichletZero,
    ExternalFlow
};

struct PoissonConfig {
    PoissonMethod method{PoissonMethod::SOR};
    std::size_t maxIterations{500};
    double tolerance{1.0e-8};
    double omega{1.7};
    PoissonBoundaryMode boundaryMode{PoissonBoundaryMode::DirichletZero};
};

struct PoissonStats {
    std::size_t iterations{0};
    double initialResidual{0.0};
    double finalResidual{0.0};
    bool converged{false};
    std::vector<double> residualHistory{};
};

class PoissonSolver {
public:
    explicit PoissonSolver(PoissonConfig config = {});

    [[nodiscard]] const PoissonConfig& config() const noexcept { return config_; }
    void setConfig(PoissonConfig config) noexcept { config_ = config; }

    PoissonStats solve(const Field<double>& rhs, Field<double>& solution) const;
    [[nodiscard]] double residualL2(const Field<double>& rhs, const Field<double>& solution) const;

private:
    PoissonConfig config_{};
};

} // namespace vortex2d
