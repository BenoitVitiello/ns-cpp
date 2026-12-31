#include "core/ParticleSystem.hpp"

#include <algorithm>
#include <cmath>

namespace vortex2d {

namespace {

Vec2 clampToDomain(const Grid2D& grid, Vec2 p)
{
    return {
        std::clamp(p.x, 0.5 * grid.dx(), grid.width() - 0.5 * grid.dx()),
        std::clamp(p.y, 0.5 * grid.dy(), grid.height() - 0.5 * grid.dy()),
    };
}

} // namespace

ParticleSystem::ParticleSystem(std::size_t count, std::uint32_t seed)
{
    settings_.count = count;
    setSeed(seed);
    resize(count);
}

void ParticleSystem::resize(std::size_t count)
{
    settings_.count = count;
    particles_.resize(count);
}

void ParticleSystem::setSeed(std::uint32_t seed)
{
    settings_.seed = seed;
    rng_.seed(seed);
}

void ParticleSystem::resetUniform(const Grid2D& grid, const ObstacleMask* obstacle)
{
    resize(settings_.count);
    for (Particle& particle : particles_) {
        particle = makeUniformParticle(grid, obstacle);
    }
}

void ParticleSystem::resetInlet(const Grid2D& grid, const ObstacleMask* obstacle)
{
    resize(settings_.count);
    for (Particle& particle : particles_) {
        particle = makeInletParticle(grid, obstacle);
    }
}

void ParticleSystem::advect(const VectorField2D& velocity,
                            const ObstacleMask& obstacle,
                            double dt,
                            double respawnRate)
{
    if (dt <= 0.0 || particles_.empty()) {
        return;
    }

    const Grid2D& grid = velocity.grid();
    const double effectiveRespawnRate = std::clamp(respawnRate, 0.0, 1.0);
    std::uniform_real_distribution<double> unit(0.0, 1.0);

    for (Particle& particle : particles_) {
        if (!particle.active || particle.age > settings_.maxAge || unit(rng_) < effectiveRespawnRate * dt) {
            respawnAtInlet(particle, grid, &obstacle);
            continue;
        }

        particle.previousPosition = particle.position;

        const Vec2 u0 = velocity.sampleClamped(particle.position.x, particle.position.y);
        const Vec2 midpoint{
            particle.position.x + 0.5 * dt * u0.x,
            particle.position.y + 0.5 * dt * u0.y,
        };
        const Vec2 u1 = velocity.sampleClamped(midpoint.x, midpoint.y);
        const Vec2 next{
            particle.position.x + dt * u1.x,
            particle.position.y + dt * u1.y,
        };

        if (!isInsideFluid(grid, obstacle, next)) {
            respawnAtInlet(particle, grid, &obstacle);
            continue;
        }

        particle.position = clampToDomain(grid, next);
        particle.age += dt;
    }
}

Particle ParticleSystem::makeUniformParticle(const Grid2D& grid, const ObstacleMask* obstacle)
{
    std::uniform_real_distribution<double> distX(0.5 * grid.dx(), grid.width() - 0.5 * grid.dx());
    std::uniform_real_distribution<double> distY(0.5 * grid.dy(), grid.height() - 0.5 * grid.dy());
    std::uniform_real_distribution<double> ageDist(0.0, settings_.maxAge);

    Particle particle{};
    for (int attempt = 0; attempt < 128; ++attempt) {
        particle.position = {distX(rng_), distY(rng_)};
        particle.previousPosition = particle.position;
        particle.age = ageDist(rng_);
        particle.active = true;
        if (obstacle == nullptr || isInsideFluid(grid, *obstacle, particle.position)) {
            return particle;
        }
    }

    particle.position = {0.5 * grid.dx(), 0.5 * grid.height()};
    particle.previousPosition = particle.position;
    particle.age = 0.0;
    particle.active = true;
    return particle;
}

Particle ParticleSystem::makeInletParticle(const Grid2D& grid, const ObstacleMask* obstacle)
{
    std::uniform_real_distribution<double> yDist(0.08 * grid.height(), 0.92 * grid.height());
    std::uniform_real_distribution<double> ageDist(0.0, 0.35 * settings_.maxAge);

    Particle particle{};
    for (int attempt = 0; attempt < 128; ++attempt) {
        particle.position = {1.5 * grid.dx(), yDist(rng_)};
        particle.previousPosition = particle.position;
        particle.age = ageDist(rng_);
        particle.active = true;
        if (obstacle == nullptr || isInsideFluid(grid, *obstacle, particle.position)) {
            return particle;
        }
    }

    return makeUniformParticle(grid, obstacle);
}

bool ParticleSystem::isInsideFluid(const Grid2D& grid, const ObstacleMask& obstacle, Vec2 position) const
{
    if (position.x < 0.0 || position.x > grid.width() || position.y < 0.0 || position.y > grid.height()) {
        return false;
    }

    const auto [i, j] = grid.cellAtClamped(position.x, position.y);
    return !obstacle.isSolid(i, j);
}

void ParticleSystem::respawnAtInlet(Particle& particle, const Grid2D& grid, const ObstacleMask* obstacle)
{
    particle = makeInletParticle(grid, obstacle);
}

} // namespace vortex2d
