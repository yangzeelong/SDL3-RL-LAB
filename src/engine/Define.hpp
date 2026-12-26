#ifndef GAME2D_ENGINE_DEFINE_HPP_
#define GAME2D_ENGINE_DEFINE_HPP_

#include <SDL3/SDL_pixels.h>
#include <glm/glm.hpp>

#include <cstdint>

namespace game2d {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;

constexpr float kWorldWidth = 2400.0f;
constexpr float kWorldHeight = 1600.0f;

constexpr float kGridCellSize = 80.0f;

struct Color {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    SDL_Color ToSDL() const { return SDL_Color{r, g, b, a}; }
};

struct FSize {
    float width = 0.0f;
    float height = 0.0f;
};

enum class ObjectLayer {
    NONE = 0,
    WORLD = 1,
    SCREEN = 2,
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_DEFINE_HPP_
