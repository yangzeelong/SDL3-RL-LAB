#ifndef GAME2D_ENGINE_RNG_HPP_
#define GAME2D_ENGINE_RNG_HPP_

#include <cstdint>
#include <random>

namespace game2d {

// Seeded random source for reproducible procedural layouts and enemy spawns.
class Rng {
public:
    Rng() : m_engine(std::random_device{}()) {}
    explicit Rng(uint32_t seed) : m_engine(seed) {}

    void SetSeed(uint32_t seed) { m_engine.seed(seed); }

    int Range(int minInclusive, int maxInclusive) {
        std::uniform_int_distribution<int> distribution(minInclusive, maxInclusive);
        return distribution(m_engine);
    }

    float Range(float minInclusive, float maxInclusive) {
        std::uniform_real_distribution<float> distribution(minInclusive, maxInclusive);
        return distribution(m_engine);
    }

    float Unit() {
        std::uniform_real_distribution<float> distribution(0.0f, 1.0f);
        return distribution(m_engine);
    }

private:
    std::mt19937 m_engine;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_RNG_HPP_
