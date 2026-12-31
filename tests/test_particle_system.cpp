#include "core/ParticleSystem.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace vortex2d;

TEST_CASE("ParticleSystem initializes requested number of fluid particles", "[particles]")
{
    const Grid2D grid(64, 32, 2.0 / 64.0, 1.0 / 32.0);
    ObstacleMask obstacle(grid);
    obstacle.addCircle(0.7, 0.5, 0.12);

    ParticleSystem particles(1000, 42);
    particles.resetInlet(grid, &obstacle);

    REQUIRE(particles.size() == 1000);
    for (const Particle& particle : particles.particles()) {
        REQUIRE(particle.position.x >= 0.0);
        REQUIRE(particle.position.x <= grid.width());
        REQUIRE(particle.position.y >= 0.0);
        REQUIRE(particle.position.y <= grid.height());
        const auto [i, j] = grid.cellAtClamped(particle.position.x, particle.position.y);
        REQUIRE_FALSE(obstacle.isSolid(i, j));
    }
}

TEST_CASE("ParticleSystem advects in a constant velocity field", "[particles]")
{
    const Grid2D grid(64, 32, 2.0 / 64.0, 1.0 / 32.0);
    ObstacleMask obstacle(grid);
    VectorField2D velocity(grid);
    velocity.fill(1.0, 0.0);

    ParticleSystem particles(1, 7);
    particles.resetUniform(grid, &obstacle);
    particles.particles().front().position = {0.25, 0.5};
    particles.particles().front().previousPosition = {0.25, 0.5};
    particles.particles().front().age = 0.0;

    particles.advect(velocity, obstacle, 0.1, 0.0);

    REQUIRE(particles.particles().front().position.x == Catch::Approx(0.35).margin(1.0e-12));
    REQUIRE(particles.particles().front().position.y == Catch::Approx(0.5).margin(1.0e-12));
}
