#pragma once

#include "core/Obstacle.hpp"
#include "core/VectorField2D.hpp"

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace vortex2d {

struct Particle {
    Vec2 position{};
    Vec2 previousPosition{};
    double age{0.0};
    bool active{true};
};

struct ParticleSystemSettings {
    std::size_t count{6000};
    double maxAge{8.0};
    double respawnRate{1.0};
    std::uint32_t seed{1337};
};

class ParticleSystem {
public:
    ParticleSystem() = default;
    explicit ParticleSystem(std::size_t count, std::uint32_t seed = 1337);

    void resize(std::size_t count);
    void setSeed(std::uint32_t seed);
    void resetUniform(const Grid2D& grid, const ObstacleMask* obstacle = nullptr);
    void resetInlet(const Grid2D& grid, const ObstacleMask* obstacle = nullptr);
    void advect(const VectorField2D& velocity, const ObstacleMask& obstacle, double dt, double respawnRate = 1.0);

    [[nodiscard]] const ParticleSystemSettings& settings() const noexcept { return settings_; }
    [[nodiscard]] ParticleSystemSettings& settings() noexcept { return settings_; }
    [[nodiscard]] std::size_t size() const noexcept { return particles_.size(); }
    [[nodiscard]] std::vector<Particle>& particles() noexcept { return particles_; }
    [[nodiscard]] const std::vector<Particle>& particles() const noexcept { return particles_; }

private:
    [[nodiscard]] Particle makeUniformParticle(const Grid2D& grid, const ObstacleMask* obstacle);
    [[nodiscard]] Particle makeInletParticle(const Grid2D& grid, const ObstacleMask* obstacle);
    [[nodiscard]] bool isInsideFluid(const Grid2D& grid, const ObstacleMask& obstacle, Vec2 position) const;
    void respawnAtInlet(Particle& particle, const Grid2D& grid, const ObstacleMask* obstacle);

    ParticleSystemSettings settings_{};
    std::vector<Particle> particles_{};
    std::mt19937 rng_{settings_.seed};
};

} // namespace vortex2d
